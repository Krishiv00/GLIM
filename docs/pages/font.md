# Fonts

`gl::Font` loads a TrueType font and answers questions about it: which glyph a character uses, how wide it is, what shape it has. It does not draw. Drawing is done by [`gl::TextRenderer`](text.md). Part of the `graphics` module.

```cpp
#include "GLIM/Graphics/Font.hpp"   // or GLIM/Graphics.hpp
```

## Loading

```cpp
gl::Font font;
if (!font.LoadFromFile("assets/Roboto-Regular.ttf")) {
    // reason is on std::cerr
}
```

A font can also be loaded from bytes you already have, such as an embedded array. The data is copied, so your buffer can be freed afterwards.

```cpp
if (!font.LoadFromMemory(bytes.data(), bytes.size())) return 1;
```

A `Font` is plain CPU data. It needs no window or OpenGL context, so it can be created at any time and copied freely.

## Characters and glyphs

A **codepoint** is a Unicode character number (`U'A'` is 65). A **glyph** is a shape inside the font, identified by its own index. Glyph `0` is the "missing character" shape, usually an empty box.

```cpp
const uint32_t glyph = font.GetGlyphIndex(U'A');

if (!font.HasGlyph(U'€')) {
    // this font would draw a box, pick another font or another symbol
}
```

There is no font fallback: one string is drawn with one font.

## Metrics

Fonts measure in **font units**. `GetUnitsPerEm()` says how many make one em, usually 1000 or 2048. The **size** you pass when drawing is the height of one em in camera units, like CSS `font-size`. To convert:

```cpp
const float scale = size / font.GetUnitsPerEm();
const float width = font.GetAdvance(glyph) * scale;
```

```text
  ----  top of line      (position.y when drawing)
   |    ascender
  ----  baseline         (letters sit here)
   |    descender        (tails of g, p, y; a negative number)
  ----
   |    line gap
  ----  top of next line
```

The overloads that take a size do the conversion for you:

```cpp
const float lineHeight = font.GetLineHeight(35.f);                  // distance between lines
const float baseline   = position.y + font.GetAscender(35.f);       // where letters sit
```

A size of 35 does not mean capital letters are 35 tall. The visible height differs from font to font.

## Kerning

Some pairs, like `AV` or `To`, look better closer together. `GetKerning` returns the adjustment in font units, usually negative or zero. It is read from the font's `GPOS` table, or from the older `kern` table. `TextRenderer` applies it automatically.

## Outlines

`GetOutline` gives the shape of a glyph as quadratic Bezier curves. Straight edges are stored as curves too. Coordinates are in font units with **y pointing up**, the origin on the baseline. You only need this for custom effects, such as turning text into particles or meshes.

```cpp
std::vector<gl::GlyphCurve> curves;
font.GetOutline(font.GetGlyphIndex(U'g'), curves);

for (const gl::GlyphCurve& c : curves) {
    // start (c.x0, c.y0), control (c.x1, c.y1), end (c.x2, c.y2)
}
```

Space and other blank glyphs give an empty list.

## Members

| Member | Description |
|---|---|
| `bool LoadFromFile(path)` | `[[nodiscard]]`. `false` on failure, with `[FONT ERROR]` on `std::cerr` |
| `bool LoadFromMemory(data, size)` | `[[nodiscard]]`. Same, from bytes |
| `bool IsLoaded() const` | Whether a load has succeeded |
| `uint32_t GetGlyphIndex(char32_t) const` | Glyph for a codepoint, `0` if missing |
| `bool HasGlyph(char32_t) const` | Whether the font has the character |
| `float GetAdvance(uint32_t glyph) const` | Pen movement after the glyph, font units |
| `float GetKerning(left, right) const` | Extra movement between two glyphs, font units |
| `void GetOutline(glyph, std::vector<GlyphCurve>&) const` | Replaces the vector with the glyph's curves |
| `float GetUnitsPerEm() const` | Font units in one em |
| `float GetAscender() const` / `GetAscender(float size) const` | Height above the baseline, in font units / scaled |
| `float GetDescender() const` | Depth below the baseline, font units, negative |
| `float GetLineHeight() const` / `GetLineHeight(float size) const` | Distance between baselines, in font units / scaled |
| `uint64_t GetId() const` | Changes on every successful load, `0` before. The renderer uses it as its cache key |
