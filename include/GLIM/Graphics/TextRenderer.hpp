#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "GL/glew.h"

#include "GLIM/Graphics/Camera.hpp"
#include "GLIM/Graphics/Font.hpp"
#include "GLIM/Graphics/Shader.hpp"
#include "GLIM/Graphics/SSBO.hpp"
#include "GLIM/Graphics/VertexArray.hpp"
#include "GLIM/System/Color.hpp"
#include "GLIM/System/Vector2.hpp"

namespace gl {
    enum class TextAlign {
        Left, Center, Right
    };

    struct TextStyle {
        float Size{35.f};
        Color FillColor{Color::White};

        TextAlign Align{TextAlign::Left};

        float WrapWidth{0.f}; // 0 = no wrap

        float LineSpacing{1.f};
        float LetterSpacing{0.f};

        Vector2f ShadowOffset{0.f, 0.f};
        Color ShadowColor{0.f, 0.f, 0.f, 0.5f};
    };

    class TextRenderer final {
    private:
        struct Instance {
            float Bounds[4];
            float Tint[4];
            float Origin[2];
            float Scale;
            uint32_t Data;
        };

        struct Glyph {
            float Bounds[4]{};
            uint32_t Data{0u};
            bool Blank{true};
        };

        struct Character {
            uint32_t Glyph;
            std::size_t Byte;
            float X;
            float Advance;
            uint32_t Line;
            bool Visible;
            bool Space;
        };

        struct Layout {
            std::vector<Character> Characters;
            std::vector<float> LineWidths;
        };

        struct FontCache {
            std::unordered_map<uint32_t, Glyph> Glyphs;
            std::unordered_map<std::string, Layout> Layouts;
        };

        const Layout& getLayout(const Font& font, std::string_view text, const TextStyle& style);
        const Glyph& getGlyph(const Font& font, uint32_t index);

        void append(std::vector<Instance>& batch, const Font& font, std::string_view text, Vector2f position, const TextStyle& style);
        void render(std::vector<Instance>& batch, const Camera& camera);

        std::unordered_map<uint64_t, FontCache> m_Fonts;
        std::string m_Key;

        std::vector<GlyphCurve> m_Curves, m_Scratch;
        std::vector<uint32_t> m_Bands;
        std::vector<Instance> m_Cached, m_Immediate;

        SSBO m_CurveBuffer{0u}, m_BandBuffer{1u}, m_InstanceBuffer{2u};
        std::size_t m_UploadedCurves{0u}, m_UploadedBands{0u};

        VertexArray m_VertexArray{PrimitiveType::TriangleStrip};
        Shader m_Shader;

    public:
        // call it after creating the window
        [[nodiscard]]
        bool Create();

        void Draw(const Camera& camera, const Font& font, std::string_view text, Vector2f position, float size = 35.f, Color color = Color::White);
        void Draw(const Camera& camera, const Font& font, std::string_view text, Vector2f position, const TextStyle& style);

        void DrawCached(const Font& font, std::string_view text, Vector2f position, float size = 35.f, Color color = Color::White);
        void DrawCached(const Font& font, std::string_view text, Vector2f position, const TextStyle& style);

        void Flush(const Camera& camera);

        // width of the widest line and total height
        [[nodiscard]]
        Vector2f Measure(const Font& font, std::string_view text, const TextStyle& style = {});

        // top of the caret placed before the byte at index
        [[nodiscard]]
        Vector2f GetCaretPosition(const Font& font, std::string_view text, std::size_t index, Vector2f position, const TextStyle& style = {});

        // byte index of the caret position closest to point, for mouse clicks
        [[nodiscard]]
        std::size_t GetIndexAt(const Font& font, std::string_view text, Vector2f point, Vector2f position, const TextStyle& style = {});

        // frees cached layouts and glyphs
        void ClearCache();
    };
}
