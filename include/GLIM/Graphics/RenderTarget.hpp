#pragma once

#include "GL/glew.h"

#include "glm/glm.hpp"

namespace gl {
    // a texture that can be drawn into, for passes that another pass then reads from
    class RenderTarget final {
    public:
        enum class Format {
            RGBA8, // colours
            RG16F  // two channels that can go past 1, so blended draws can add up
        };

    private:
        // the viewport from before Bind, put back by Unbind
        static inline GLint s_SavedViewport[4]{0, 0, 0, 0};
        static inline bool s_Active{false};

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

        // makes the texture, what was in an old one is gone
        // with mipmaps the texture also has all its smaller sizes for the shader to read, GenerateMipmaps fills them
        [[nodiscard]]
        bool Create(unsigned int width, unsigned int height, Format format, bool mipmaps = false, bool depth = false);

        void Release();

        // everything is drawn into the target until Unbind, the viewport is set to its size
        void Bind() const;

        // draws into the window again and puts the viewport back to what it was before Bind
        static void Unbind();

        // lets shaders read the texture on the given texture unit
        void BindTexture(unsigned int unit) const;

        void GenerateMipmaps() const;

        // clears the depth buffer too when the target has one
        void Clear(glm::vec4 color = glm::vec4(0.f)) const;

        // copies the whole target into the bottom left corner of the window, the sizes have to match to fill it
        void BlitToWindow() const;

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
