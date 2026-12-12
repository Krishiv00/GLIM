#pragma once

#include "GL/glew.h"

#include "glm/glm.hpp"

namespace gl {
    class RenderTarget final {
    public:
        enum class Format {
            RGBA8,
            RG16F
        };

    private:
        // the viewport from before Bind, put back by Unbind
        static GLint s_SavedViewport[4];
        static bool s_Active;

        unsigned int m_Framebuffer{0u};
        unsigned int m_Texture{0u};
        unsigned int m_Depth{0u};

        unsigned int m_Width{0u};
        unsigned int m_Height{0u};

    public:
        RenderTarget() = default;

        ~RenderTarget();

        RenderTarget(const RenderTarget&) = delete;
        RenderTarget& operator=(const RenderTarget&) = delete;

        RenderTarget(RenderTarget&& other) noexcept
            : m_Framebuffer(other.m_Framebuffer), m_Texture(other.m_Texture), m_Depth(other.m_Depth), m_Width(other.m_Width), m_Height(other.m_Height) {
            other.m_Framebuffer = 0u;
            other.m_Texture = 0u;
            other.m_Depth = 0u;
            other.m_Width = 0u;
            other.m_Height = 0u;
        }

        RenderTarget& operator=(RenderTarget&& other) noexcept {
            if (this != &other) {
                Release();

                m_Framebuffer = other.m_Framebuffer;
                m_Texture = other.m_Texture;
                m_Depth = other.m_Depth;
                m_Width = other.m_Width;
                m_Height = other.m_Height;

                other.m_Framebuffer = 0u;
                other.m_Texture = 0u;
                other.m_Depth = 0u;
                other.m_Width = 0u;
                other.m_Height = 0u;
            }

            return *this;
        }

        [[nodiscard]]
        bool Create(unsigned int width, unsigned int height, Format format, bool mipmaps = false, bool depth = false);

        void Release();

        void Bind() const;

        static void Unbind();

        void BindTexture(unsigned int unit) const;

        void GenerateMipmaps() const;

        void Clear(glm::vec4 color = glm::vec4(0.f)) const;

        void Blit() const;

        [[nodiscard]]
        inline unsigned int GetId() const noexcept {
            return m_Texture;
        }

        [[nodiscard]]
        inline unsigned int GetWidth() const noexcept {
            return m_Width;
        }

        [[nodiscard]]
        inline unsigned int GetHeight() const noexcept {
            return m_Height;
        }
    };
}
