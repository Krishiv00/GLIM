#include <algorithm>

#include "GLIM/Graphics/RenderTarget.hpp"

using namespace gl;

GLint RenderTarget::s_SavedViewport[4]{0, 0, 0, 0};
bool RenderTarget::s_Active{false};

RenderTarget::~RenderTarget() {
    Release();
}

bool RenderTarget::Create(unsigned int width, unsigned int height, Format format, bool mipmaps, bool depth) {
    Release();

    if (width == 0u || height == 0u) return false;

    const unsigned int internalFormat = format == Format::RGBA8 ? GL_RGBA8 : GL_RG16F;

    // every level is half the size of the one before it, down to a single pixel
    int levels = 1;
    if (mipmaps) {
        for (unsigned int size = std::max(width, height); size > 1u; size >>= 1u) ++levels;
    }

    glCreateTextures(GL_TEXTURE_2D, 1, &m_Texture);
    glTextureStorage2D(m_Texture, levels, internalFormat, width, height);

    glTextureParameteri(m_Texture, GL_TEXTURE_MIN_FILTER, mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTextureParameteri(m_Texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_Texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_Texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glCreateFramebuffers(1, &m_Framebuffer);
    glNamedFramebufferTexture(m_Framebuffer, GL_COLOR_ATTACHMENT0, m_Texture, 0);

    if (depth) {
        glCreateRenderbuffers(1, &m_Depth);
        glNamedRenderbufferStorage(m_Depth, GL_DEPTH_COMPONENT24, width, height);
        glNamedFramebufferRenderbuffer(m_Framebuffer, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_Depth);
    }

    m_Width = width;
    m_Height = height;

    if (glCheckNamedFramebufferStatus(m_Framebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        Release();

        return false;
    }

    return true;
}

void RenderTarget::Release() {
    if (m_Framebuffer) glDeleteFramebuffers(1, &m_Framebuffer);
    if (m_Texture) glDeleteTextures(1, &m_Texture);
    if (m_Depth) glDeleteRenderbuffers(1, &m_Depth);

    m_Framebuffer = 0u;
    m_Texture = 0u;
    m_Depth = 0u;
    m_Width = 0u;
    m_Height = 0u;
}

void RenderTarget::Bind() const {
    if (!s_Active) {
        glGetIntegerv(GL_VIEWPORT, s_SavedViewport);
        s_Active = true;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
    glViewport(0, 0, static_cast<GLsizei>(m_Width), static_cast<GLsizei>(m_Height));
}

void RenderTarget::Unbind() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (s_Active) {
        glViewport(s_SavedViewport[0], s_SavedViewport[1], s_SavedViewport[2], s_SavedViewport[3]);
        s_Active = false;
    }
}

void RenderTarget::BindTexture(unsigned int unit) const {
    glBindTextureUnit(unit, m_Texture);
}

void RenderTarget::GenerateMipmaps() const {
    glGenerateTextureMipmap(m_Texture);
}

void RenderTarget::Clear(glm::vec4 color) const {
    glClearNamedFramebufferfv(m_Framebuffer, GL_COLOR, 0, &color.x);

    if (m_Depth) {
        const float depth = 1.f;
        glClearNamedFramebufferfv(m_Framebuffer, GL_DEPTH, 0, &depth);
    }
}

void RenderTarget::Blit() const {
    const GLint width = static_cast<GLint>(m_Width);
    const GLint height = static_cast<GLint>(m_Height);

    glBlitNamedFramebuffer(m_Framebuffer, 0, 0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}
