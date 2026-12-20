#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "GLIM/Graphics/Model.hpp"

namespace gl::detail {
    bool LoadObj(const std::filesystem::path& filepath, std::vector<Model::Mesh>& meshes, std::vector<Model::Material>& materials);
    bool ReadFile(const std::filesystem::path& filepath, std::string& contents);

    std::filesystem::path ResolveTexture(const std::filesystem::path& path, const std::filesystem::path& root);

    Vector3f FaceNormal(const std::vector<Vector3f>& polygon);

    void Triangulate(const std::vector<Vector3f>& polygon, std::vector<std::uint32_t>& triangles);
    void GenerateNormals(std::vector<Model::Vertex>& vertices, const std::vector<std::uint32_t>& indices);
}
