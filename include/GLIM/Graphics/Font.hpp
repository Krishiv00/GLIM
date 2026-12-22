#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace gl {
    // one quadratic Bezier
    struct GlyphCurve {
        float x0, y0, x1, y1, x2, y2;
    };

    class Font final {
    private:
        struct Table {
            std::size_t offset{0}, length{0};
        };

        [[nodiscard]]
        uint8_t u8(std::size_t at) const noexcept;

        [[nodiscard]]
        uint16_t u16(std::size_t at) const noexcept;

        [[nodiscard]]
        int16_t i16(std::size_t at) const noexcept;

        [[nodiscard]]
        uint32_t u32(std::size_t at) const noexcept;

        [[nodiscard]]
        bool parse();

        void findKerningLookups();

        void appendGlyph(uint32_t glyph, const float(&transform)[6], int depth, int& budget, std::vector<GlyphCurve>& out) const;

        [[nodiscard]]
        int coverageIndex(std::size_t table, uint32_t glyph) const noexcept;

        [[nodiscard]]
        uint32_t glyphClass(std::size_t table, uint32_t glyph) const noexcept;

        [[nodiscard]]
        bool pairAdjustment(std::size_t subtable, uint32_t left, uint32_t right, int& out) const noexcept;

        std::vector<uint8_t> m_Data;

        Table m_Glyf, m_Loca, m_Hmtx, m_Kern, m_Gpos;
        std::size_t m_Cmap{0};
        int m_CmapFormat{0};

        std::vector<std::vector<std::size_t>> m_PairLookups;

        uint32_t m_GlyphCount{0};
        uint32_t m_MetricCount{0};

        bool m_LongLoca{false};
        float m_UnitsPerEm{0.f}, m_Ascender{0.f}, m_Descender{0.f}, m_LineGap{0.f};

        // unique per successful load, so caches never confuse two fonts
        uint64_t m_Id{0};

    public:
        [[nodiscard]]
        bool LoadFromFile(const std::filesystem::path& filepath);

        [[nodiscard]]
        bool LoadFromMemory(const void* data, std::size_t size);

        [[nodiscard]]
        inline bool IsLoaded() const noexcept {
            return m_Id != 0u;
        }

        [[nodiscard]]
        inline bool HasGlyph(char32_t codepoint) const noexcept {
            return GetGlyphIndex(codepoint) != 0u;
        }

        [[nodiscard]]
        inline float GetAscender(float size) const noexcept {
            return IsLoaded() ? m_Ascender * size / m_UnitsPerEm : 0.f;
        }

        [[nodiscard]]
        inline float GetLineHeight(float size) const noexcept {
            return IsLoaded() ? GetLineHeight() * size / m_UnitsPerEm : 0.f;
        }

        [[nodiscard]]
        uint32_t GetGlyphIndex(char32_t codepoint) const noexcept;

        [[nodiscard]]
        float GetAdvance(uint32_t glyph) const noexcept;

        [[nodiscard]]
        float GetKerning(uint32_t left, uint32_t right) const noexcept;

        void GetOutline(uint32_t glyph, std::vector<GlyphCurve>& out) const;

        [[nodiscard]]
        inline float GetUnitsPerEm() const noexcept {
            return m_UnitsPerEm;
        }

        [[nodiscard]]
        inline float GetAscender() const noexcept {
            return m_Ascender;
        }

        [[nodiscard]]
        inline float GetDescender() const noexcept {
            return m_Descender;
        }

        [[nodiscard]]
        inline float GetLineHeight() const noexcept {
            return m_Ascender - m_Descender + m_LineGap;
        }

        [[nodiscard]]
        inline uint64_t GetId() const noexcept {
            return m_Id;
        }
    };
}
