#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

#include "GLIM/Graphics/Texture.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "STB/stb_image.h"

using namespace gl;

#pragma region Texture

Texture::~Texture() {
    if (m_Handle) glDeleteTextures(1, &m_Handle);
}

void Texture::SetBinding(unsigned int binding) {
    m_Binding = binding;
}

void Texture::Bind() const {
    assert(m_Handle && "texture has not been loaded yet");
    glActiveTexture(GL_TEXTURE0 + m_Binding);
    glBindTexture(GL_TEXTURE_2D, m_Handle);
}

bool Texture::LoadFromFile(const std::filesystem::path& filepath) {
    stbi_set_flip_vertically_on_load(true);

    int w, h, nc;

    uint8_t* data = stbi_load(filepath.string().c_str(), &w, &h, &nc, 0);

    if (!data) {
        std::cerr << "[TEXTURE ERROR] failed to load " << filepath.string() << ": " << stbi_failure_reason() << std::endl;
        return false;
    }

    unsigned int internalFormat, format;

    switch (nc) {
    case 1: internalFormat = GL_R8; format = GL_RED; break;
    case 2: internalFormat = GL_RG8; format = GL_RG; break;
    case 3: internalFormat = GL_RGB8; format = GL_RGB; break;
    case 4: internalFormat = GL_RGBA8; format = GL_RGBA; break;
    default:
        stbi_image_free(data);
        std::cerr << "[TEXTURE ERROR] unsupported channel count in " << filepath.string() << std::endl;
        return false;
    }

    if (m_Handle) glDeleteTextures(1, &m_Handle);
    glCreateTextures(GL_TEXTURE_2D, 1, &m_Handle);

    int levels = 1;
    for (int size = std::max(w, h); size > 1; size >>= 1) ++levels;

    glTextureStorage2D(m_Handle, levels, internalFormat, w, h);

    GLint previousAlignment;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTextureSubImage2D(m_Handle, 0, 0, 0, w, h, format, GL_UNSIGNED_BYTE, data);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

    glGenerateTextureMipmap(m_Handle);

    stbi_image_free(data);

    SetRepeated(true);
    SetSmooth(false);

    return true;
}

void Texture::Clear(glm::vec4 color) {
    glClearTexImage(m_Handle, 0, GL_RGBA, GL_FLOAT, &color);
}

void Texture::SetSmooth(bool smooth) {
    assert(m_Handle && "texture has not been loaded yet");

    glTextureParameteri(m_Handle, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    glTextureParameteri(m_Handle, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
}

void Texture::SetRepeated(bool repeated) {
    assert(m_Handle && "texture has not been loaded yet");

    const unsigned int wrapMode = repeated ? GL_REPEAT : GL_CLAMP_TO_EDGE;

    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_S, wrapMode);
    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_T, wrapMode);
}

#pragma region Gpu Texture

GpuTexture::~GpuTexture() {
    if (m_Handle) glDeleteTextures(1, &m_Handle);
}

void GpuTexture::SetBinding(unsigned int binding) {
    m_Binding = binding;
}

void GpuTexture::Bind() const {
    assert(m_Handle && "image has not been loaded yet");
    glBindTexture(GL_TEXTURE_2D, m_Handle);
    glBindImageTexture(m_Binding, m_Handle, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
}

void GpuTexture::Create(unsigned int width, unsigned int height) {
    if (m_Handle) glDeleteTextures(1, &m_Handle);
    glCreateTextures(GL_TEXTURE_2D, 1, &m_Handle);

    glTextureStorage2D(m_Handle, 1, GL_RGBA32F, width, height);

    // starts out as zeros
    glClearTexImage(m_Handle, 0, GL_RGBA, GL_FLOAT, nullptr);

    SetRepeated(true);
    SetSmooth(false);

    Bind();
}

void GpuTexture::Clear(glm::vec4 color) {
    glClearTexImage(m_Handle, 0, GL_RGBA, GL_FLOAT, &color);
}

void GpuTexture::SetSmooth(bool smooth) {
    assert(m_Handle && "image has not been loaded yet");

    glTextureParameteri(m_Handle, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTextureParameteri(m_Handle, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
}

void GpuTexture::SetRepeated(bool repeated) {
    assert(m_Handle && "image has not been loaded yet");

    const unsigned int wrapMode = repeated ? GL_REPEAT : GL_CLAMP_TO_EDGE;

    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_S, wrapMode);
    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_T, wrapMode);
}

#pragma region Cubemap

CubemapTexture::~CubemapTexture() {
    if (m_Handle) glDeleteTextures(1, &m_Handle);
}

void CubemapTexture::SetBinding(unsigned int binding) {
    m_Binding = binding;
}

void CubemapTexture::Bind() const {
    assert(m_Handle && "cubemap has not been loaded yet");
    glActiveTexture(GL_TEXTURE0 + m_Binding);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_Handle);
}

bool CubemapTexture::LoadFromFile(const std::filesystem::path& filepath) {
    stbi_set_flip_vertically_on_load(false);

    int w, h, nc;
    uint8_t* data = stbi_load(filepath.string().c_str(), &w, &h, &nc, 4);

    if (!data) {
        std::cerr << "[TEXTURE ERROR] failed to load " << filepath.string() << ": " << stbi_failure_reason() << std::endl;
        return false;
    }

    int faceW = w / 4;
    int faceH = h / 3;

    if (faceW == 0 || faceH == 0) {
        stbi_image_free(data);
        std::cerr << "[TEXTURE ERROR] cubemap image is too small: " << filepath.string() << std::endl;
        return false;
    }

    const int faceOffsets[6][2] = {
        {2, 1}, // +X
        {0, 1}, // -X
        {1, 0}, // +Y
        {1, 2}, // -Y
        {1, 1}, // +Z
        {3, 1}, // -Z
    };

    if (m_Handle) glDeleteTextures(1, &m_Handle);
    glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &m_Handle);

    glTextureStorage2D(m_Handle, 1, GL_RGBA8, faceW, faceH);

    std::vector<uint8_t> face(faceW * faceH * 4);

    for (int i = 0; i < 6; ++i) {
        const int ox = faceOffsets[i][0] * faceW;
        const int oy = faceOffsets[i][1] * faceH;

        for (int row = 0; row < faceH; ++row) {
            const uint8_t* src = data + ((oy + row) * w + ox) * 4;
            uint8_t* dst = face.data() + row * faceW * 4;
            std::memcpy(dst, src, faceW * 4);
        }

        glTextureSubImage3D(m_Handle, 0, 0, 0, i, faceW, faceH, 1, GL_RGBA, GL_UNSIGNED_BYTE, face.data());
    }

    SetSmooth(true);

    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_Handle, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    stbi_image_free(data);

    return true;
}

void CubemapTexture::SetSmooth(bool smooth) {
    assert(m_Handle && "cubemap has not been loaded yet");

    glTextureParameteri(m_Handle, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTextureParameteri(m_Handle, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
}
