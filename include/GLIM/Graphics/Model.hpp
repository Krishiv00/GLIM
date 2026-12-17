#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "GLIM/System/Vector2.hpp"
#include "GLIM/System/Vector3.hpp"

namespace gl {
    class Model {
    public:
        struct Vertex {
            Vector3f Position;
            Vector3f Normal;
            Vector2f TexCoord;
        };

        struct Material {
            std::string Name;

            Vector3f Ambient, Diffuse, Specular, Emission;

            float Shininess{0.f};
            float Opacity{1.f};
            float IndexOfRefraction{1.f};

            std::optional<int> Illumination;
            std::optional<float> Roughness;
            std::optional<float> Metallic;

            std::filesystem::path AmbientMap, DiffuseMap, SpecularMap, ShininessMap, EmissionMap;
            std::filesystem::path OpacityMap, BumpMap, NormalMap, RoughnessMap, MetallicMap;
        };

        struct Mesh {
            std::string Name;
            std::vector<Vertex> Vertices;
            std::vector<std::uint32_t> Indices;
            int MaterialIndex{-1};
        };

    private:
        std::string m_Name;
        std::vector<Mesh> m_Meshes;
        std::vector<Material> m_Materials;

    public:
        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        [[nodiscard]]
        static bool IsSupported(const std::filesystem::path& filepath);

        [[nodiscard]]
        const Material* GetMaterial(const Mesh& mesh) const;

        bool GetBounds(Vector3f& min, Vector3f& max) const;

        [[nodiscard]]
        std::size_t GetTriangleCount() const;

        [[nodiscard]]
        inline const std::string& GetName() const noexcept {
            return m_Name;
        }

        [[nodiscard]]
        inline const std::vector<Mesh>& GetMeshes() const noexcept {
            return m_Meshes;
        }

        [[nodiscard]]
        inline const std::vector<Material>& GetMaterials() const noexcept {
            return m_Materials;
        }
    };
}
