#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace gl {
    class Image {
    private:
        unsigned int m_Width{0u};
        unsigned int m_Height{0u};
        unsigned int m_Channels{0u};

        std::vector<std::uint8_t> m_Pixels;

    public:
        Image() = default;

        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath, bool flip = true);

        void Create(unsigned int width, unsigned int height, unsigned int channels = 4u, std::uint8_t value = 0u);

        void Resize(unsigned int width, unsigned int height);

        void Convert(unsigned int channels);

        [[nodiscard]]
        inline bool Empty() const noexcept {
            return m_Pixels.empty();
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
        inline unsigned int GetChannels() const noexcept {
            return m_Channels;
        }

        [[nodiscard]]
        inline const std::uint8_t* GetData() const noexcept {
            return m_Pixels.data();
        }

        [[nodiscard]]
        inline std::uint8_t* GetData() noexcept {
            return m_Pixels.data();
        }
    };
}
