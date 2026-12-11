#pragma once

#include <cassert>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include "GL/glew.h"

#include "GLIM/Graphics/TypeTraits.hpp"
#include "GLIM/Graphics/Camera.hpp"

namespace gl {
    // remembers uniform locations, asking the driver every time is slow
    class UniformCache final {
    private:
        struct Hash {
            using is_transparent = void;

            std::size_t operator()(std::string_view name) const noexcept {
                return std::hash<std::string_view>{}(name);
            }
        };

        mutable std::unordered_map<std::string, GLint, Hash, std::equal_to<>> m_Locations;

    public:
        [[nodiscard]]
        GLint Get(unsigned int program, std::string_view name) const {
            if (const auto it = m_Locations.find(name); it != m_Locations.end()) return it->second;

            std::string key(name);
            const GLint location = glGetUniformLocation(program, key.c_str());
            m_Locations.emplace(std::move(key), location);

            return location;
        }

        // has to be called when the program changes
        void Clear() {
            m_Locations.clear();
        }
    };

    // owns a program object, shared by all shader types
    class ShaderBase {
    private:
        static inline unsigned int s_CurrentlyBound{0u};

        UniformCache m_Uniforms;

    protected:
        unsigned int m_Handle{0u};

        ShaderBase() = default;

        ~ShaderBase() {
            Release();
        }

        ShaderBase(const ShaderBase&) = delete;
        ShaderBase& operator=(const ShaderBase&) = delete;

        ShaderBase(ShaderBase&& other) noexcept
            : m_Uniforms(std::move(other.m_Uniforms)), m_Handle(std::exchange(other.m_Handle, 0u)) {}

        ShaderBase& operator=(ShaderBase&& other) noexcept {
            if (this != &other) {
                Release();

                m_Handle = std::exchange(other.m_Handle, 0u);
                m_Uniforms = std::move(other.m_Uniforms);
            }

            return *this;
        }

        void Release() noexcept;

        void Adopt(unsigned int program) noexcept;

    public:
        template<typename T, typename... Args>
        void SetUniform(std::string_view name, Args... args) const {
            assert(m_Handle && "shader has not been loaded yet");

            Use();

            const GLint location = m_Uniforms.Get(m_Handle, name);
            if (location == -1) return;

            UniformTraits<T, sizeof...(Args)>::Set(location, args...);
        }

        void Use() const;

        static inline void InvalidateBinding() noexcept {
            s_CurrentlyBound = 0u;
        }

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }
    };

    class Shader final : public ShaderBase {
    public:
        Shader() = default;
        Shader(std::string_view vertSource, std::string_view fragSource);

        using ShaderBase::SetUniform;

        inline void SetUniform(std::string_view name, const Camera& camera) const {
            SetUniform<glm::mat4>(name, camera.GetVP());
        }

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& vertFilepath, const std::filesystem::path& fragFilepath);

        [[nodiscard]]
        bool LoadFromSource(std::string_view vertSource, std::string_view fragSource);
    };

    class ComputeShader final : public ShaderBase {
    private:
        // work group size declared by the shader
        Vector3u m_LocalSize{1u, 1u, 1u};

    public:
        ComputeShader() = default;
        explicit ComputeShader(std::string_view source);

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        [[nodiscard]]
        bool LoadFromSource(std::string_view source);

        void Dispatch(unsigned int x, unsigned int y = 1u, unsigned int z = 1u) const;
        void DispatchThreads(unsigned int x, unsigned int y = 1u, unsigned int z = 1u) const;

        [[nodiscard]]
        inline Vector3u GetLocalSize() const noexcept {
            return m_LocalSize;
        }
    };

    inline void Barrier(BarrierType type) {
        glMemoryBarrier(static_cast<unsigned int>(type));
    }
}
