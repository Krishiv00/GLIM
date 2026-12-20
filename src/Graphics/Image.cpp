#include <cassert>
#include <algorithm>
#include <cmath>
#include <iostream>

#include "GLIM/Graphics/Image.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "STB/stb_image.h"

using namespace gl;

bool Image::LoadFromFile(const std::filesystem::path& filepath, bool flip) {
    stbi_set_flip_vertically_on_load(flip);

    int w, h, nc;
    std::uint8_t* data = stbi_load(filepath.string().c_str(), &w, &h, &nc, 0);

    if (!data) {
        std::cerr << "[IMAGE ERROR] failed to load " << filepath.string() << ": " << stbi_failure_reason() << std::endl;
        return false;
    }

    m_Width = static_cast<unsigned int>(w);
    m_Height = static_cast<unsigned int>(h);
    m_Channels = static_cast<unsigned int>(nc);

    m_Pixels.assign(data, data + static_cast<std::size_t>(w) * h * nc);

    stbi_image_free(data);

    return true;
}

void Image::Create(unsigned int width, unsigned int height, unsigned int channels, std::uint8_t value) {
    assert(channels >= 1u && channels <= 4u && "an image has 1 to 4 channels");

    m_Width = width;
    m_Height = height;
    m_Channels = channels;

    m_Pixels.assign(static_cast<std::size_t>(width) * height * channels, value);
}

void Image::Resize(unsigned int width, unsigned int height) {
    if (m_Pixels.empty() || width == 0u || height == 0u) return;
    if (width == m_Width && height == m_Height) return;

    std::vector<std::uint8_t> resized(static_cast<std::size_t>(width) * height * m_Channels);

    const float scaleX = static_cast<float>(m_Width) / width;
    const float scaleY = static_cast<float>(m_Height) / height;

    for (unsigned int y = 0; y < height; ++y) {
        const float fy = std::max((y + 0.5f) * scaleY - 0.5f, 0.f);
        const unsigned int y0 = std::min(static_cast<unsigned int>(fy), m_Height - 1u);
        const unsigned int y1 = std::min(y0 + 1u, m_Height - 1u);
        const float ty = fy - y0;

        for (unsigned int x = 0; x < width; ++x) {
            const float fx = std::max((x + 0.5f) * scaleX - 0.5f, 0.f);
            const unsigned int x0 = std::min(static_cast<unsigned int>(fx), m_Width - 1u);
            const unsigned int x1 = std::min(x0 + 1u, m_Width - 1u);
            const float tx = fx - x0;

            for (unsigned int c = 0; c < m_Channels; ++c) {
                auto at = [&](unsigned int px, unsigned int py) {
                    return static_cast<float>(m_Pixels[(static_cast<std::size_t>(py) * m_Width + px) * m_Channels + c]);
                    };

                const float top = at(x0, y0) + (at(x1, y0) - at(x0, y0)) * tx;
                const float bottom = at(x0, y1) + (at(x1, y1) - at(x0, y1)) * tx;

                resized[(static_cast<std::size_t>(y) * width + x) * m_Channels + c] = static_cast<std::uint8_t>(top + (bottom - top) * ty + 0.5f);
            }
        }
    }

    m_Pixels = std::move(resized);
    m_Width = width;
    m_Height = height;
}

void Image::Convert(unsigned int channels) {
    assert(channels >= 1u && channels <= 4u && "an image has 1 to 4 channels");

    if (m_Pixels.empty() || channels == m_Channels) return;

    std::vector<std::uint8_t> converted(static_cast<std::size_t>(m_Width) * m_Height * channels);

    for (std::size_t i = 0, count = static_cast<std::size_t>(m_Width) * m_Height; i < count; ++i) {
        const std::uint8_t* src = &m_Pixels[i * m_Channels];
        std::uint8_t* dst = &converted[i * channels];

        const bool gray = m_Channels <= 2u;
        const bool grayAlpha = m_Channels == 2u;

        for (unsigned int c = 0; c < channels; ++c) {
            if (gray && channels >= 3u) dst[c] = c < 3u ? src[0] : (grayAlpha ? src[1] : 255u);
            else if (c < m_Channels) dst[c] = src[c];
            else dst[c] = c == 3u ? 255u : 0u;
        }
    }

    m_Pixels = std::move(converted);
    m_Channels = channels;
}
