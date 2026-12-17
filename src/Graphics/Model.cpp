#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iterator>

#include "GLIM/Graphics/Model.hpp"

#include "ModelFormats/Formats.hpp"

using namespace gl;

struct Loader {
    const char* Extension;
    bool (*Load)(const std::filesystem::path&, std::vector<Model::Mesh>&, std::vector<Model::Material>&);
};

static const Loader Loaders[]{
    {".obj", detail::LoadObj}
};

static std::string Lowercase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

bool Model::LoadFromFile(const std::filesystem::path& filepath) {
    const std::string extension = Lowercase(filepath.extension().string());

    for (const Loader& loader : Loaders) {
        if (extension != loader.Extension) continue;

        std::vector<Mesh> meshes;
        std::vector<Material> materials;

        if (!loader.Load(filepath, meshes, materials)) return false;

        m_Name = filepath.stem().string();
        m_Meshes = std::move(meshes);
        m_Materials = std::move(materials);

        return true;
    }

    std::cerr << "[MODEL ERROR] unsupported format " << filepath.string() << std::endl;
    return false;
}

bool Model::IsSupported(const std::filesystem::path& filepath) {
    const std::string extension = Lowercase(filepath.extension().string());

    return std::any_of(std::begin(Loaders), std::end(Loaders), [&extension](const Loader& loader) {
        return extension == loader.Extension;
    });
}

const Model::Material* Model::GetMaterial(const Mesh& mesh) const {
    const bool valid = mesh.MaterialIndex >= 0 && mesh.MaterialIndex < static_cast<int>(m_Materials.size());
    return valid ? &m_Materials[mesh.MaterialIndex] : nullptr;
}

bool Model::GetBounds(Vector3f& min, Vector3f& max) const {
    bool any = false;

    for (const auto& mesh : m_Meshes) {
        for (const auto& vertex : mesh.Vertices) {
            const Vector3f& p = vertex.Position;

            if (!any) {
                min = max = p;
                any = true;
                continue;
            }

            min = {std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z)};
            max = {std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z)};
        }
    }

    return any;
}

std::size_t Model::GetTriangleCount() const {
    std::size_t count = 0;

    for (const auto& mesh : m_Meshes) count += mesh.Indices.size() / 3;

    return count;
}
