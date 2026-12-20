#pragma once

#include <cstdint>
#include <filesystem>

#include "GL/glew.h"

#include "glm/glm.hpp"

#include "GLIM/Graphics/Image.hpp"

namespace gl {
    namespace detail {
        bool IsBindlessSupported();

        std::uint64_t MakeBindless(unsigned int texture, std::uint64_t& handle);
        void DropBindless(std::uint64_t& handle);
    }

    class Texture {
    private:
        unsigned int m_Handle{0u};
        unsigned int m_Binding{0u};
        std::uint64_t m_Bindless{0u};

    public:
        ~Texture();

        Texture() = default;
        Texture(unsigned int binding) : m_Binding(binding) {}

        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        Texture(Texture&& other) noexcept : m_Handle(other.m_Handle), m_Binding(other.m_Binding), m_Bindless(other.m_Bindless) {
            other.m_Handle = 0u;
            other.m_Bindless = 0u;
        }

        Texture& operator=(Texture&& other) noexcept {
            if (this != &other) {
                ReleaseBindless();
                if (m_Handle) glDeleteTextures(1, &m_Handle);

                m_Handle = other.m_Handle;
                m_Binding = other.m_Binding;
                m_Bindless = other.m_Bindless;

                other.m_Handle = 0u;
                other.m_Bindless = 0u;
            }

            return *this;
        }

        void SetBinding(unsigned int binding);

        void Bind() const;

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        [[nodiscard]]
        bool LoadFromImage(const Image& image);

        void Clear(glm::vec4 color = glm::vec4(0.f, 0.f, 0.f, 1.f));

        void SetSmooth(bool smooth);
        void SetRepeated(bool repeated);

        [[nodiscard]]
        std::uint64_t GetBindlessHandle();

        void ReleaseBindless();

        [[nodiscard]]
        static inline bool IsBindlessSupported() {
            return detail::IsBindlessSupported();
        }

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline unsigned int GetBinding() const noexcept {
            return m_Binding;
        }
    };

    class GpuTexture {
    private:
        unsigned int m_Handle{0u};
        unsigned int m_Binding{0u};

    public:
        ~GpuTexture();

        GpuTexture() = default;
        GpuTexture(unsigned int binding) : m_Binding(binding) {}

        GpuTexture(const GpuTexture&) = delete;
        GpuTexture& operator=(const GpuTexture&) = delete;

        GpuTexture(GpuTexture&& other) noexcept : m_Handle(other.m_Handle), m_Binding(other.m_Binding) {
            other.m_Handle = 0u;
        }

        GpuTexture& operator=(GpuTexture&& other) noexcept {
            if (this != &other) {
                if (m_Handle) glDeleteTextures(1, &m_Handle);

                m_Handle = other.m_Handle;
                m_Binding = other.m_Binding;

                other.m_Handle = 0u;
            }

            return *this;
        }

        void SetBinding(unsigned int binding);

        void Bind() const;

        void Create(unsigned int width, unsigned int height);

        void Clear(glm::vec4 color = glm::vec4(0.f, 0.f, 0.f, 1.f));

        void SetSmooth(bool smooth);
        void SetRepeated(bool repeated);

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline unsigned int GetBinding() const noexcept {
            return m_Binding;
        }
    };

    class CubemapTexture {
    private:
        unsigned int m_Handle{0u};
        unsigned int m_Binding{0u};

    public:
        ~CubemapTexture();

        CubemapTexture() = default;
        CubemapTexture(unsigned int binding) : m_Binding(binding) {}

        CubemapTexture(const CubemapTexture&) = delete;
        CubemapTexture& operator=(const CubemapTexture&) = delete;

        CubemapTexture(CubemapTexture&& other) noexcept : m_Handle(other.m_Handle), m_Binding(other.m_Binding) {
            other.m_Handle = 0u;
        }

        CubemapTexture& operator=(CubemapTexture&& other) noexcept {
            if (this != &other) {
                if (m_Handle) glDeleteTextures(1, &m_Handle);
                m_Handle = other.m_Handle;
                m_Binding = other.m_Binding;
                other.m_Handle = 0u;
            }

            return *this;
        }

        void SetBinding(unsigned int binding);
        void Bind() const;

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        void SetSmooth(bool smooth);

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline unsigned int GetBinding() const noexcept {
            return m_Binding;
        }
    };

    class TextureArray {
    private:
        unsigned int m_Handle{0u};
        unsigned int m_Binding{0u};
        unsigned int m_Width{0u};
        unsigned int m_Height{0u};
        unsigned int m_Layers{0u};
        bool m_Mipmaps{false};
        std::uint64_t m_Bindless{0u};

    public:
        ~TextureArray();

        TextureArray() = default;
        TextureArray(unsigned int binding) : m_Binding(binding) {}

        TextureArray(const TextureArray&) = delete;
        TextureArray& operator=(const TextureArray&) = delete;

        TextureArray(TextureArray&& other) noexcept
            : m_Handle(other.m_Handle), m_Binding(other.m_Binding), m_Width(other.m_Width), m_Height(other.m_Height), m_Layers(other.m_Layers), m_Mipmaps(other.m_Mipmaps), m_Bindless(other.m_Bindless) {
            other.m_Handle = 0u;
            other.m_Bindless = 0u;
        }

        TextureArray& operator=(TextureArray&& other) noexcept {
            if (this != &other) {
                ReleaseBindless();
                if (m_Handle) glDeleteTextures(1, &m_Handle);

                m_Handle = other.m_Handle;
                m_Binding = other.m_Binding;
                m_Width = other.m_Width;
                m_Height = other.m_Height;
                m_Layers = other.m_Layers;
                m_Mipmaps = other.m_Mipmaps;
                m_Bindless = other.m_Bindless;

                other.m_Handle = 0u;
                other.m_Bindless = 0u;
            }

            return *this;
        }

        void SetBinding(unsigned int binding);

        void Bind() const;

        [[nodiscard]]
        bool Create(unsigned int width, unsigned int height, unsigned int layers, bool mipmaps = false);

        bool SetLayer(unsigned int layer, Image image);

        [[nodiscard]]
        bool SetLayerFromFile(unsigned int layer, const std::filesystem::path& filepath);

        void SetSmooth(bool smooth);
        void SetRepeated(bool repeated);

        [[nodiscard]]
        std::uint64_t GetBindlessHandle();

        void ReleaseBindless();

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Handle;
        }

        [[nodiscard]]
        inline unsigned int GetBinding() const noexcept {
            return m_Binding;
        }

        [[nodiscard]]
        inline unsigned int GetWidth() const noexcept {
            return m_Width;
        }

        [[nodiscard]]
        inline unsigned int GetHeight() const noexcept {
            return m_Height;
        }

        [[nodiscard]]
        inline unsigned int GetLayers() const noexcept {
            return m_Layers;
        }
    };
}
