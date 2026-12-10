#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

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

    class Shader final {
    private:
        unsigned int m_Handle{0u};
        UniformCache m_Uniforms;

    public:
        Shader() = default;
        Shader(std::string_view vertSource, std::string_view fragSource);

        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        Shader(Shader&& other) noexcept : m_Handle(other.m_Handle), m_Uniforms(std::move(other.m_Uniforms)) {
            other.m_Handle = 0u;
        }

        Shader& operator=(Shader&& other) noexcept {
            if (this != &other) {
                if (m_Handle) glDeleteProgram(m_Handle);

                m_Handle = other.m_Handle;
                m_Uniforms = std::move(other.m_Uniforms);
                other.m_Handle = 0u;
            }

            return *this;
        }

        template<typename T, typename... Args>
        void SetUniform(std::string_view name, Args... args) const {
            const GLint location = m_Uniforms.Get(m_Handle, name);
            if (location == -1) return;

            UniformTraits<T, sizeof...(Args)>::Set(location, args...);
        }

        inline void SetUniform(std::string_view name, const Camera& camera) const {
            SetUniform<glm::mat4>(name, camera.GetVP());
        }

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& vertFilepath, const std::filesystem::path& fragFilepath);

        [[nodiscard]]
        bool LoadFromSource(std::string_view vertSource, std::string_view fragSource);

        void Use() const;

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }
    };

    class ComputeShader final {
    private:
        unsigned int m_Handle{0u};

        UniformCache m_Uniforms;

        // work group size declared by the shader
        Vector3u m_LocalSize{1u, 1u, 1u};

    public:
        ComputeShader() = default;
        explicit ComputeShader(std::string_view source);

        ~ComputeShader();

        ComputeShader(const ComputeShader&) = delete;
        ComputeShader& operator=(const ComputeShader&) = delete;

        ComputeShader(ComputeShader&& other) noexcept
            : m_Handle(other.m_Handle), m_Uniforms(std::move(other.m_Uniforms)), m_LocalSize(other.m_LocalSize) {
            other.m_Handle = 0u;
        }

        ComputeShader& operator=(ComputeShader&& other) noexcept {
            if (this != &other) {
                if (m_Handle) glDeleteProgram(m_Handle);

                m_Handle = other.m_Handle;
                m_Uniforms = std::move(other.m_Uniforms);
                m_LocalSize = other.m_LocalSize;

                other.m_Handle = 0u;
            }

            return *this;
        }

        template<typename T, typename... Args>
        void SetUniform(std::string_view name, Args... args) const {
            const GLint location = m_Uniforms.Get(m_Handle, name);
            if (location == -1) return;

            UniformTraits<T, sizeof...(Args)>::Set(location, args...);
        }

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        [[nodiscard]]
        bool LoadFromSource(std::string_view source);

        void Use() const;

        void Dispatch(unsigned int x, unsigned int y = 1u, unsigned int z = 1u) const;

        void DispatchThreads(unsigned int x, unsigned int y = 1u, unsigned int z = 1u) const;

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline Vector3u GetLocalSize() const noexcept {
            return m_LocalSize;
        }
    };

    inline void Barrier(BarrierType type) {
        glMemoryBarrier(static_cast<unsigned int>(type));
    }
}
