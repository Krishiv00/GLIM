#include <atomic>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>

#include "GLIM/Graphics/Font.hpp"

using namespace gl;

uint8_t Font::u8(std::size_t at) const noexcept {
    return at < m_Data.size() ? m_Data[at] : 0u;
}

uint16_t Font::u16(std::size_t at) const noexcept {
    return static_cast<uint16_t>((u8(at) << 8) | u8(at + 1));
}

int16_t Font::i16(std::size_t at) const noexcept {
    return static_cast<int16_t>(u16(at));
}

uint32_t Font::u32(std::size_t at) const noexcept {
    return (static_cast<uint32_t>(u16(at)) << 16) | u16(at + 2);
}

bool Font::LoadFromFile(const std::filesystem::path& filepath) {
    std::ifstream file(filepath, std::ios::binary);

    if (!file) {
        std::cerr << "[FONT ERROR] failed to open file: " << filepath.string() << std::endl;
        return false;
    }

    const std::vector<char> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};

    return LoadFromMemory(bytes.data(), bytes.size());
}

bool Font::LoadFromMemory(const void* data, std::size_t size) {
    const auto* bytes = static_cast<const uint8_t*>(data);

    Font loaded;
    loaded.m_Data.assign(bytes, bytes + size);

    if (!loaded.parse()) {
        std::cerr << "[FONT ERROR] not a supported TrueType font" << std::endl;
        return false;
    }

    static std::atomic<uint64_t> nextId{1};
    loaded.m_Id = nextId++;

    *this = std::move(loaded);

    return true;
}

bool Font::parse() {
    const uint32_t version = u32(0);
    if (version != 0x00010000u && version != 0x74727565u) return false;

    Table head, maxp, cmap, hhea;

    const unsigned int tableCount = u16(4);

    for (unsigned int i = 0; i < tableCount; ++i) {
        const std::size_t record = 12 + i * 16;
        const uint32_t tag = u32(record);
        const Table table{u32(record + 8), u32(record + 12)};

        if (table.offset > m_Data.size() || table.length > m_Data.size() - table.offset) return false;

        const auto is = [tag](const char* name) {
            return tag == ((uint32_t(name[0]) << 24) | (uint32_t(name[1]) << 16) | (uint32_t(name[2]) << 8) | uint32_t(name[3]));
            };

        if (is("head")) head = table;
        else if (is("maxp")) maxp = table;
        else if (is("cmap")) cmap = table;
        else if (is("hhea")) hhea = table;
        else if (is("hmtx")) m_Hmtx = table;
        else if (is("loca")) m_Loca = table;
        else if (is("glyf")) m_Glyf = table;
        else if (is("kern")) m_Kern = table;
        else if (is("GPOS")) m_Gpos = table;
    }

    for (const Table& t : {head, maxp, cmap, hhea, m_Hmtx, m_Loca, m_Glyf}) {
        if (!t.length) return false;
    }

    m_UnitsPerEm = u16(head.offset + 18);
    m_LongLoca = i16(head.offset + 50) != 0;
    m_GlyphCount = u16(maxp.offset + 4);
    m_Ascender = i16(hhea.offset + 4);
    m_Descender = i16(hhea.offset + 6);
    m_LineGap = i16(hhea.offset + 8);
    m_MetricCount = u16(hhea.offset + 34);

    if (m_UnitsPerEm <= 0.f || !m_GlyphCount || !m_MetricCount) return false;

    // prefer format 12 (full unicode) over format 4 (basic plane only)
    const unsigned int encodings = u16(cmap.offset + 2);

    for (unsigned int i = 0; i < encodings; ++i) {
        const std::size_t record = cmap.offset + 4 + i * 8;
        const unsigned int platform = u16(record), encoding = u16(record + 2);
        const std::size_t subtable = cmap.offset + u32(record + 4);
        const int format = u16(subtable);

        const bool unicode = platform == 0 || (platform == 3 && (encoding == 1 || encoding == 10));

        if (unicode && (format == 4 || format == 12) && format > m_CmapFormat) {
            m_Cmap = subtable;
            m_CmapFormat = format;
        }
    }

    if (!m_CmapFormat) return false;

    findKerningLookups();

    return true;
}

uint32_t Font::GetGlyphIndex(char32_t c) const noexcept {
    if (m_CmapFormat == 12) {
        uint32_t low = 0, high = u32(m_Cmap + 12);

        while (low < high) {
            const uint32_t mid = low + (high - low) / 2;
            const std::size_t group = m_Cmap + 16 + std::size_t(mid) * 12;

            if (c < u32(group)) high = mid;
            else if (c > u32(group + 4)) low = mid + 1;
            else return u32(group + 8) + (c - u32(group));
        }
    } else if (m_CmapFormat == 4 && c <= 0xFFFF) {
        const std::size_t segments = u16(m_Cmap + 6) / 2;
        const std::size_t ends = m_Cmap + 14, starts = ends + segments * 2 + 2;
        const std::size_t deltas = starts + segments * 2, ranges = deltas + segments * 2;

        for (std::size_t i = 0; i < segments; ++i) {
            if (c > u16(ends + i * 2)) continue;

            const uint32_t start = u16(starts + i * 2);
            if (c < start) break;

            const uint32_t delta = u16(deltas + i * 2), range = u16(ranges + i * 2);
            if (!range) return (c + delta) & 0xFFFF;

            const uint32_t glyph = u16(ranges + i * 2 + range + (c - start) * 2);
            return glyph ? (glyph + delta) & 0xFFFF : 0u;
        }
    }

    return 0u;
}

float Font::GetAdvance(uint32_t glyph) const noexcept {
    if (!m_MetricCount) return 0.f;

    const uint32_t index = glyph < m_MetricCount ? glyph : m_MetricCount - 1;
    return u16(m_Hmtx.offset + index * 4);
}

void Font::GetOutline(uint32_t glyph, std::vector<GlyphCurve>& out) const {
    out.clear();

    const float identity[6] = {1.f, 0.f, 0.f, 1.f, 0.f, 0.f};
    int budget = 256; // for malicious composite glyph

    appendGlyph(glyph, identity, 0, budget, out);
}

void Font::appendGlyph(uint32_t glyph, const float(&m)[6], int depth, int& budget, std::vector<GlyphCurve>& out) const {
    if (glyph >= m_GlyphCount || depth > 6 || --budget < 0) return;

    const auto location = [this](uint32_t i) -> std::size_t {
        return m_LongLoca ? u32(m_Loca.offset + std::size_t(i) * 4) : u16(m_Loca.offset + std::size_t(i) * 2) * 2u;
        };

    const std::size_t begin = location(glyph), end = location(glyph + 1);
    if (end <= begin || end > m_Glyf.length) return;

    std::size_t at = m_Glyf.offset + begin;
    const int contours = i16(at);
    at += 10;

    // composite glyph
    if (contours < 0) {
        unsigned int flags = 0;

        do {
            flags = u16(at);
            const uint32_t child = u16(at + 2);
            at += 4;

            float c[6] = {1.f, 0.f, 0.f, 1.f, 0.f, 0.f};

            const bool words = flags & 0x1;

            if (flags & 0x2) {
                c[4] = words ? i16(at) : static_cast<int8_t>(u8(at));
                c[5] = words ? i16(at + 2) : static_cast<int8_t>(u8(at + 1));
            }
            at += words ? 4 : 2;

            const auto fixed = [this](std::size_t p) { return i16(p) / 16384.f; };

            if (flags & 0x8) {
                c[0] = c[3] = fixed(at); at += 2;
            } else if (flags & 0x40) {
                c[0] = fixed(at); c[3] = fixed(at + 2); at += 4;
            } else if (flags & 0x80) {
                c[0] = fixed(at); c[1] = fixed(at + 2); c[2] = fixed(at + 4); c[3] = fixed(at + 6);
                at += 8;
            }

            const float combined[6] = {
                m[0] * c[0] + m[2] * c[1], m[1] * c[0] + m[3] * c[1],
                m[0] * c[2] + m[2] * c[3], m[1] * c[2] + m[3] * c[3],
                m[0] * c[4] + m[2] * c[5] + m[4], m[1] * c[4] + m[3] * c[5] + m[5]
            };

            appendGlyph(child, combined, depth + 1, budget, out);
        } while ((flags & 0x20) && budget > 0);

        return;
    }

    if (!contours) return;

    const std::size_t points = std::size_t(u16(at + (contours - 1) * 2)) + 1;
    const std::size_t endsAt = at;

    at += contours * 2;
    at += 2 + u16(at); // skip hinting instructions

    std::vector<uint8_t> flags;
    flags.reserve(points);

    while (flags.size() < points) {
        const uint8_t flag = u8(at++);
        flags.push_back(flag);

        if (flag & 0x8) {
            for (int repeat = u8(at++); repeat > 0 && flags.size() < points; --repeat) flags.push_back(flag);
        }
    }

    struct Point {
        float x, y; bool on;
    };

    std::vector<Point> p(points);

    const auto readAxis = [&](uint8_t isShort, uint8_t sameOrPositive, float Point::* axis) {
        int value = 0;

        for (std::size_t i = 0; i < points; ++i) {
            if (flags[i] & isShort) {
                const int delta = u8(at++);
                value += (flags[i] & sameOrPositive) ? delta : -delta;
            } else if (!(flags[i] & sameOrPositive)) {
                value += i16(at);
                at += 2;
            }

            p[i].*axis = static_cast<float>(value);
        }
        };

    readAxis(0x2, 0x10, &Point::x);
    readAxis(0x4, 0x20, &Point::y);

    for (std::size_t i = 0; i < points; ++i) {
        const float x = p[i].x, y = p[i].y;
        p[i] = {m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5], (flags[i] & 0x1) != 0};
    }

    const auto middle = [](Point a, Point b) { return Point{(a.x + b.x) * .5f, (a.y + b.y) * .5f, true}; };

    std::size_t first = 0;

    for (int c = 0; c < contours; ++c) {
        const std::size_t last = u16(endsAt + c * 2);
        if (last >= points || last < first) break;

        const std::size_t count = last - first + 1;

        Point start = p[first];
        std::size_t skip = 1;

        if (!start.on) {
            if (p[last].on) start = p[last];
            else start = middle(p[first], p[last]);
            skip = 0;
        }

        Point current = start, control{};
        bool hasControl = false;

        const auto emit = [&](Point ctrl, Point to) {
            out.push_back({current.x, current.y, ctrl.x, ctrl.y, to.x, to.y});
            current = to;
            };

        for (std::size_t i = skip; i < count; ++i) {
            const Point next = p[first + i];

            if (next.on) {
                emit(hasControl ? control : middle(current, next), next);
                hasControl = false;
            } else {
                if (hasControl) emit(control, middle(control, next));
                control = next;
                hasControl = true;
            }
        }

        // close the contour
        emit(hasControl ? control : middle(current, start), start);

        first = last + 1;
    }
}

#pragma region Kerning

void Font::findKerningLookups() {
    if (!m_Gpos.length) return;

    const std::size_t base = m_Gpos.offset;
    const std::size_t features = base + u16(base + 6), lookups = base + u16(base + 8);

    std::vector<bool> used(u16(lookups), false);

    for (unsigned int f = 0; f < u16(features); ++f) {
        const std::size_t record = features + 2 + f * 6;
        if (u32(record) != 0x6B65726Eu) continue; // 'kern'

        const std::size_t feature = features + u16(record + 4);

        for (unsigned int i = 0; i < u16(feature + 2); ++i) {
            const unsigned int index = u16(feature + 4 + i * 2);
            if (index < used.size()) used[index] = true;
        }
    }

    for (std::size_t i = 0; i < used.size(); ++i) {
        if (!used[i]) continue;

        const std::size_t lookup = lookups + u16(lookups + 2 + i * 2);
        const unsigned int type = u16(lookup);

        std::vector<std::size_t> subtables;

        for (unsigned int s = 0; s < u16(lookup + 4); ++s) {
            const std::size_t subtable = lookup + u16(lookup + 6 + s * 2);

            if (type == 2) subtables.push_back(subtable);
            else if (type == 9 && u16(subtable + 2) == 2) subtables.push_back(subtable + u32(subtable + 4));
        }

        if (!subtables.empty()) m_PairLookups.push_back(std::move(subtables));
    }
}

int Font::coverageIndex(std::size_t table, uint32_t glyph) const noexcept {
    const unsigned int format = u16(table);
    std::size_t low = 0, high = u16(table + 2);

    while (low < high) {
        const std::size_t mid = (low + high) / 2;

        if (format == 1) {
            const uint32_t value = u16(table + 4 + mid * 2);

            if (glyph < value) high = mid;
            else if (glyph > value) low = mid + 1;
            else return static_cast<int>(mid);
        } else {
            const std::size_t range = table + 4 + mid * 6;

            if (glyph < u16(range)) high = mid;
            else if (glyph > u16(range + 2)) low = mid + 1;
            else return static_cast<int>(u16(range + 4) + glyph - u16(range));
        }
    }

    return -1;
}

uint32_t Font::glyphClass(std::size_t table, uint32_t glyph) const noexcept {
    if (u16(table) == 1) {
        const uint32_t start = u16(table + 2), count = u16(table + 4);

        return (glyph >= start && glyph < start + count) ? u16(table + 6 + (glyph - start) * 2) : 0u;
    }

    for (unsigned int i = 0; i < u16(table + 2); ++i) {
        const std::size_t range = table + 4 + i * 6;
        if (glyph >= u16(range) && glyph <= u16(range + 2)) return u16(range + 4);
    }

    return 0u;
}

bool Font::pairAdjustment(std::size_t t, uint32_t left, uint32_t right, int& out) const noexcept {
    const int covered = coverageIndex(t + u16(t + 2), left);
    if (covered < 0) return false;

    const unsigned int format = u16(t), format1 = u16(t + 4), format2 = u16(t + 6);

    const auto bytes = [](unsigned int f) {
        std::size_t n = 0;
        for (; f; f >>= 1) n += (f & 1) * 2;
        return n;
        };

    const std::size_t size1 = bytes(format1), size2 = bytes(format2);
    const std::size_t advanceAt = bytes(format1 & 0x3);
    const auto advance = [&](std::size_t value) { return (format1 & 0x4) ? i16(value + advanceAt) : 0; };

    if (format == 1) {
        const std::size_t set = t + u16(t + 10 + covered * 2);
        const std::size_t stride = 2 + size1 + size2;

        std::size_t low = 0, high = u16(set);

        while (low < high) {
            const std::size_t mid = (low + high) / 2;
            const std::size_t record = set + 2 + mid * stride;

            if (right < u16(record)) high = mid;
            else if (right > u16(record)) low = mid + 1;
            else {
                out = advance(record + 2); return true;
            }
        }
    } else if (format == 2) {
        const uint32_t class1 = glyphClass(t + u16(t + 8), left);
        const uint32_t class2 = glyphClass(t + u16(t + 10), right);
        const std::size_t count1 = u16(t + 12), count2 = u16(t + 14);

        if (class1 < count1 && class2 < count2) {
            out = advance(t + 16 + (class1 * count2 + class2) * (size1 + size2));
            return true;
        }
    }

    return false;
}

float Font::GetKerning(uint32_t left, uint32_t right) const noexcept {
    // modern fonts kern through GPOS
    if (!m_PairLookups.empty()) {
        int total = 0;

        for (const auto& lookup : m_PairLookups) {
            for (const std::size_t subtable : lookup) {
                int value = 0;

                if (pairAdjustment(subtable, left, right, value)) {
                    total += value;
                    break;
                }
            }
        }

        return static_cast<float>(total);
    }

    // old style kern table, first horizontal format 0 subtable
    const std::size_t sub = m_Kern.offset + 4;
    if (!m_Kern.length || u16(m_Kern.offset) != 0 || u16(sub + 4) != 1) return 0.f;

    const uint32_t key = (left << 16) | right;
    std::size_t low = 0, high = u16(sub + 6);

    while (low < high) {
        const std::size_t mid = (low + high) / 2;
        const std::size_t pair = sub + 14 + mid * 6;

        if (key < u32(pair)) high = mid;
        else if (key > u32(pair)) low = mid + 1;
        else return i16(pair + 4);
    }

    return 0.f;
}
