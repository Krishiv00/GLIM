#include <algorithm>
#include <cmath>
#include <limits>

#include "GLIM/Graphics/TextRenderer.hpp"

using namespace gl;

static constexpr const char* VertexSource = R"(#version 450 core
struct Instance { vec4 bounds; vec4 color; vec2 origin; float scale; uint glyph; };

layout(std430, binding = 2) readonly buffer Instances { Instance instances[]; };

uniform mat4 uVP;
uniform vec2 uViewport;

out vec2 vCoord;
flat out vec4 vColor;
flat out vec4 vBounds;
flat out uint vGlyph;

void main() {
    Instance g = instances[gl_InstanceID];
    vec2 corner = vec2(gl_VertexID & 1, gl_VertexID >> 1);

    vec2 px = vec2(length(uVP[0].xy * uViewport), length(uVP[1].xy * uViewport)) * 0.5;
    vec2 pad = 1.0 / max(px * g.scale, vec2(1e-6));

    vCoord = mix(g.bounds.xy - pad, g.bounds.zw + pad, corner);
    vColor = g.color;
    vBounds = g.bounds;
    vGlyph = g.glyph;

    gl_Position = uVP * vec4(g.origin + vec2(vCoord.x, -vCoord.y) * g.scale, 0.0, 1.0);
}
)";

static constexpr const char* FragmentSource = R"(#version 450 core
layout(std430, binding = 0) readonly buffer Curves { float curves[]; };
layout(std430, binding = 1) readonly buffer Bands { uint bands[]; };

in vec2 vCoord;
flat in vec4 vColor;
flat in vec4 vBounds;
flat in uint vGlyph;

out vec4 oColor;

vec2 trace(uint header, uint bandCount, int axis, float ppu) {
    int other = 1 - axis;
    float extent = max(vBounds[other + 2] - vBounds[other], 1e-4);
    int band = clamp(int((vCoord[other] - vBounds[other]) / extent * float(bandCount)), 0, int(bandCount) - 1);

    uint offset = bands[header + uint(band) * 2u];
    uint count = bands[header + uint(band) * 2u + 1u];

    float coverage = 0.0, weight = 0.0;

    for (uint i = 0u; i < count; ++i) {
        uint c = bands[offset + i] * 6u;

        vec2 p0 = vec2(curves[c], curves[c + 1u]) - vCoord;
        vec2 p1 = vec2(curves[c + 2u], curves[c + 3u]) - vCoord;
        vec2 p2 = vec2(curves[c + 4u], curves[c + 5u]) - vCoord;

        if (axis == 1) { p0 = p0.yx; p1 = p1.yx; p2 = p2.yx; }
        if (max(max(p0.x, p1.x), p2.x) * ppu < -0.5) break;

        uint code = (0x2E74u >> ((p0.y > 0.0 ? 2u : 0u) + (p1.y > 0.0 ? 4u : 0u) + (p2.y > 0.0 ? 8u : 0u))) & 3u;
        if (code == 0u) continue;

        vec2 a = p0 - 2.0 * p1 + p2;
        vec2 b = p0 - p1;

        float t1, t2;

        if (abs(a.y) < 0.01) {
            t1 = t2 = p0.y / (2.0 * b.y);
        } else {
            float d = sqrt(max(b.y * b.y - a.y * p0.y, 0.0));
            t1 = (b.y - d) / a.y;
            t2 = (b.y + d) / a.y;
        }

        if ((code & 1u) != 0u) {
            float x = ((a.x * t1 - 2.0 * b.x) * t1 + p0.x) * ppu;
            coverage += clamp(x + 0.5, 0.0, 1.0);
            weight = max(weight, clamp(1.0 - abs(x) * 2.0, 0.0, 1.0));
        }

        if (code > 1u) {
            float x = ((a.x * t2 - 2.0 * b.x) * t2 + p0.x) * ppu;
            coverage -= clamp(x + 0.5, 0.0, 1.0);
            weight = max(weight, clamp(1.0 - abs(x) * 2.0, 0.0, 1.0));
        }
    }

    return vec2(coverage, weight);
}

void main() {
    vec2 ppu = 1.0 / max(fwidth(vCoord), vec2(1e-6));

    uint hCount = bands[vGlyph], vCount = bands[vGlyph + 1u];

    vec2 h = trace(vGlyph + 2u, hCount, 0, ppu.x);
    vec2 v = trace(vGlyph + 2u + hCount * 2u, vCount, 1, ppu.y);

    float blended = abs(h.x * h.y - v.x * v.y) / max(h.y + v.y, 1e-4);
    float coverage = clamp(max(blended, min(abs(h.x), abs(v.x))), 0.0, 1.0);

    if (coverage <= 0.0) discard;

    oColor = vec4(vColor.rgb, vColor.a * coverage);
}
)";

// invalid bytes become U+FFFD
static char32_t NextCodepoint(std::string_view s, std::size_t& i) {
    const auto lead = static_cast<unsigned char>(s[i++]);
    if (lead < 0x80) return lead;

    const int extra = (lead >= 0xF0 && lead <= 0xF4) ? 3 : (lead >= 0xE0 && lead < 0xF0) ? 2 : (lead >= 0xC2 && lead < 0xE0) ? 1 : 0;
    if (!extra) return 0xFFFD;

    char32_t c = lead & (0x3F >> extra);

    for (int n = 0; n < extra; ++n) {
        if (i >= s.size() || (static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) return 0xFFFD;
        c = (c << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
    }

    return c;
}

template<typename T>
static void Sync(SSBO& buffer, const std::vector<T>& data, std::size_t& uploaded) {
    const std::size_t bytes = data.size() * sizeof(T);

    if (bytes > buffer.GetSize()) {
        buffer.Allocate(bytes * 2u);
        uploaded = 0u;
    }

    if (bytes > uploaded) {
        buffer.Update(reinterpret_cast<const char*>(data.data()) + uploaded, bytes - uploaded, uploaded);
        uploaded = bytes;
    }
}

bool TextRenderer::Create() {
    return m_Shader.GetId() || m_Shader.LoadFromSource(VertexSource, FragmentSource);
}

#pragma region Layout

const TextRenderer::Layout& TextRenderer::getLayout(const Font& font, std::string_view text, const TextStyle& style) {
    auto& layouts = m_Fonts[font.GetId()].Layouts;

    const float units = font.GetUnitsPerEm() / style.Size;
    const float key[2] = {style.WrapWidth * units, style.LetterSpacing * units};
    const float wrap = key[0], spacing = key[1];

    m_Key.assign(reinterpret_cast<const char*>(key), sizeof(key));
    m_Key.append(text);

    if (const auto it = layouts.find(m_Key); it != layouts.end()) return it->second;
    if (layouts.size() >= 1024u) layouts.clear();

    Layout layout;
    auto& characters = layout.Characters;

    float pen = 0.f;
    uint32_t line = 0u, previous = 0u;
    std::size_t lineStart = 0u, breakAt = 0u;

    for (std::size_t i = 0u; i < text.size();) {
        const std::size_t byte = i;
        const char32_t c = NextCodepoint(text, i);

        if (c == U'\r') continue;

        if (c == U'\n') {
            characters.push_back({0u, byte, pen, 0.f, line, false, false});

            pen = 0.f;
            previous = 0u;
            ++line;
            lineStart = breakAt = characters.size();
            continue;
        }

        const bool space = c == U' ' || c == U'\t';
        const uint32_t glyph = font.GetGlyphIndex(space ? U' ' : c);
        const float advance = font.GetAdvance(glyph) * (c == U'\t' ? 4.f : 1.f);

        if (previous && !space) pen += font.GetKerning(previous, glyph);

        characters.push_back({glyph, byte, pen, advance, line, !space, space});

        pen += advance + spacing;
        previous = space ? 0u : glyph;

        if (space) {
            breakAt = characters.size();
        } else if (wrap > 0.f && pen - spacing > wrap && characters.size() - 1u > lineStart) {
            // move the current word down, or just this character if the word alone is too long
            const std::size_t from = breakAt > lineStart ? breakAt : characters.size() - 1u;
            const float shift = characters[from].X;

            // spaces left at the end of the line must not count towards its width
            for (std::size_t n = from; n > lineStart && characters[n - 1u].Space; --n) characters[n - 1u].Advance = -1.f;

            ++line;

            for (std::size_t n = from; n < characters.size(); ++n) {
                characters[n].X -= shift;
                characters[n].Line = line;
            }

            pen -= shift;
            lineStart = breakAt = from;
        }
    }

    characters.push_back({0u, text.size(), pen, 0.f, line, false, false});

    layout.LineWidths.assign(line + 1u, 0.f);

    for (const Character& c : characters) {
        if (c.Advance > 0.f) layout.LineWidths[c.Line] = std::max(layout.LineWidths[c.Line], c.X + c.Advance);
    }

    return layouts.emplace(m_Key, std::move(layout)).first->second;
}

static float AlignOffset(TextAlign align, float width) noexcept {
    if (align == TextAlign::Center) return width * 0.5f;
    if (align == TextAlign::Right) return width;
    return 0.f;
}

#pragma region Glyphs

const TextRenderer::Glyph& TextRenderer::getGlyph(const Font& font, uint32_t index) {
    auto& glyphs = m_Fonts[font.GetId()].Glyphs;

    if (const auto it = glyphs.find(index); it != glyphs.end()) return it->second;

    font.GetOutline(index, m_Scratch);

    Glyph glyph;
    glyph.Blank = m_Scratch.empty();

    if (!glyph.Blank) {
        float* b = glyph.Bounds;
        b[0] = b[2] = m_Scratch[0].x0;
        b[1] = b[3] = m_Scratch[0].y0;

        for (const GlyphCurve& c : m_Scratch) {
            b[0] = std::min({b[0], c.x0, c.x1, c.x2});
            b[1] = std::min({b[1], c.y0, c.y1, c.y2});
            b[2] = std::max({b[2], c.x0, c.x1, c.x2});
            b[3] = std::max({b[3], c.y0, c.y1, c.y2});
        }

        const auto firstCurve = static_cast<uint32_t>(m_Curves.size());
        m_Curves.insert(m_Curves.end(), m_Scratch.begin(), m_Scratch.end());

        const auto bandCount = static_cast<uint32_t>(std::clamp<std::size_t>(m_Scratch.size() / 3, 1, 16));

        glyph.Data = static_cast<uint32_t>(m_Bands.size());
        m_Bands.push_back(bandCount);
        m_Bands.push_back(bandCount);

        const std::size_t headers = m_Bands.size();
        m_Bands.resize(headers + bandCount * 4);

        std::vector<std::pair<float, uint32_t>> members;

        for (int axis = 0; axis < 2; ++axis) {
            const int other = 1 - axis;
            const float step = (b[other + 2] - b[other]) / static_cast<float>(bandCount);

            for (uint32_t band = 0; band < bandCount; ++band) {
                const float low = b[other] + step * band - 1.f;
                const float high = b[other] + step * (band + 1) + 1.f;

                members.clear();

                for (std::size_t i = 0; i < m_Scratch.size(); ++i) {
                    const float v[6] = {m_Scratch[i].x0, m_Scratch[i].y0, m_Scratch[i].x1,
                        m_Scratch[i].y1, m_Scratch[i].x2, m_Scratch[i].y2};

                    const float minOther = std::min({v[other], v[other + 2], v[other + 4]});
                    const float maxOther = std::max({v[other], v[other + 2], v[other + 4]});

                    if (minOther == maxOther || maxOther < low || minOther > high) continue;

                    members.emplace_back(std::max({v[axis], v[axis + 2], v[axis + 4]}), firstCurve + static_cast<uint32_t>(i));
                }

                std::sort(members.begin(), members.end(), [](const auto& l, const auto& r) { return l.first > r.first; });

                const std::size_t header = headers + (axis * bandCount + band) * 2;
                m_Bands[header] = static_cast<uint32_t>(m_Bands.size());
                m_Bands[header + 1] = static_cast<uint32_t>(members.size());

                for (const auto& member : members) m_Bands.push_back(member.second);
            }
        }
    }

    return glyphs.emplace(index, glyph).first->second;
}

#pragma region Drawing

void TextRenderer::append(std::vector<Instance>& batch, const Font& font, std::string_view text, Vector2f position, const TextStyle& style) {
    if (!font.IsLoaded() || text.empty() || style.Size <= 0.f) return;

    const Layout& layout = getLayout(font, text, style);
    const float scale = style.Size / font.GetUnitsPerEm();
    const float lineHeight = font.GetLineHeight(style.Size) * style.LineSpacing;

    const auto pass = [&](Vector2f offset, Color color) {
        for (const Character& c : layout.Characters) {
            if (!c.Visible) continue;

            const Glyph& g = getGlyph(font, c.Glyph);
            if (g.Blank) continue;

            const float x = position.x - AlignOffset(style.Align, layout.LineWidths[c.Line] * scale) + c.X * scale;
            const float baseline = std::round(position.y + font.GetAscender(style.Size) + c.Line * lineHeight);

            batch.push_back({
                {g.Bounds[0], g.Bounds[1], g.Bounds[2], g.Bounds[3]},
                {color.r, color.g, color.b, color.a},
                {x + offset.x, baseline + offset.y},
                scale,
                g.Data
            });
        }
        };

    if (style.ShadowOffset.x != 0.f || style.ShadowOffset.y != 0.f) pass(style.ShadowOffset, style.ShadowColor);

    pass({0.f, 0.f}, style.FillColor);
}

void TextRenderer::render(std::vector<Instance>& batch, const Camera& camera) {
    if (!m_Shader.GetId() || batch.empty()) {
        batch.clear();
        return;
    }

    Sync(m_CurveBuffer, m_Curves, m_UploadedCurves);
    Sync(m_BandBuffer, m_Bands, m_UploadedBands);
    m_InstanceBuffer.Upload(batch);

    m_CurveBuffer.Bind();
    m_BandBuffer.Bind();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    m_Shader.SetUniform("uVP", camera);
    m_Shader.SetUniform<float>("uViewport", static_cast<float>(viewport[2]), static_cast<float>(viewport[3]));

    // text is drawn on top, with blending. put the state back afterwards
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    const GLboolean blend = glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);

    m_VertexArray.DrawEmpty(4u, static_cast<unsigned int>(batch.size()));

    if (depth) glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    if (!blend) glDisable(GL_BLEND);

    batch.clear();
}

void TextRenderer::Draw(const Camera& camera, const Font& font, std::string_view text, Vector2f position, float size, Color color) {
    Draw(camera, font, text, position, TextStyle{.Size = size, .FillColor = color});
}

void TextRenderer::Draw(const Camera& camera, const Font& font, std::string_view text, Vector2f position, const TextStyle& style) {
    append(m_Immediate, font, text, position, style);
    render(m_Immediate, camera);
}

void TextRenderer::DrawCached(const Font& font, std::string_view text, Vector2f position, float size, Color color) {
    DrawCached(font, text, position, TextStyle{.Size = size, .FillColor = color});
}

void TextRenderer::DrawCached(const Font& font, std::string_view text, Vector2f position, const TextStyle& style) {
    append(m_Cached, font, text, position, style);
}

void TextRenderer::Flush(const Camera& camera) {
    render(m_Cached, camera);
}

#pragma region Queries

Vector2f TextRenderer::Measure(const Font& font, std::string_view text, const TextStyle& style) {
    if (!font.IsLoaded() || style.Size <= 0.f) return {0.f, 0.f};

    const Layout& layout = getLayout(font, text, style);
    const float width = *std::max_element(layout.LineWidths.begin(), layout.LineWidths.end());
    const float height = font.GetLineHeight(style.Size) * (1.f + (layout.LineWidths.size() - 1u) * style.LineSpacing);

    return {width * style.Size / font.GetUnitsPerEm(), height};
}

Vector2f TextRenderer::GetCaretPosition(const Font& font, std::string_view text, std::size_t index, Vector2f position, const TextStyle& style) {
    if (!font.IsLoaded() || style.Size <= 0.f) return position;

    const Layout& layout = getLayout(font, text, style);
    const float scale = style.Size / font.GetUnitsPerEm();

    auto it = std::find_if(layout.Characters.begin(), layout.Characters.end(), [index](const Character& c) { return c.Byte >= index; });
    if (it == layout.Characters.end()) --it;

    return {
        position.x - AlignOffset(style.Align, layout.LineWidths[it->Line] * scale) + it->X * scale,
        position.y + it->Line * font.GetLineHeight(style.Size) * style.LineSpacing
    };
}

std::size_t TextRenderer::GetIndexAt(const Font& font, std::string_view text, Vector2f point, Vector2f position, const TextStyle& style) {
    if (!font.IsLoaded() || style.Size <= 0.f) return 0u;

    const Layout& layout = getLayout(font, text, style);
    const float scale = style.Size / font.GetUnitsPerEm();
    const float lineHeight = font.GetLineHeight(style.Size) * style.LineSpacing;

    const float row = lineHeight > 0.f ? std::floor((point.y - position.y) / lineHeight) : 0.f;
    const auto line = static_cast<uint32_t>(std::clamp(row, 0.f, static_cast<float>(layout.LineWidths.size() - 1u)));
    const float x = (point.x - position.x + AlignOffset(style.Align, layout.LineWidths[line] * scale)) / scale;

    std::size_t best = 0u;
    float bestDistance = std::numeric_limits<float>::max();

    for (const Character& c : layout.Characters) {
        if (c.Line != line || std::abs(c.X - x) >= bestDistance) continue;

        best = c.Byte;
        bestDistance = std::abs(c.X - x);
    }

    return best;
}

void TextRenderer::ClearCache() {
    m_Cached.clear();
    m_Fonts.clear();
    m_Curves.clear();
    m_Bands.clear();
    m_UploadedCurves = m_UploadedBands = 0u;
}
