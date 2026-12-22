# Text

`gl::TextRenderer` draws text on the GPU, straight from the curves of a [`gl::Font`](font.md). There are no texture atlases, so text stays sharp at any size, zoom or rotation. Part of the `graphics` module.

```cpp
#include "GLIM/Graphics/TextRenderer.hpp"   // or GLIM/Graphics.hpp
```

## Complete program

```cpp
#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "Text", gl::Mode::Mode2D);

    gl::TextRenderer text;         // declare after the window
    if (!text.Create()) return 1;

    gl::Font font;
    if (!font.LoadFromFile("C:/Windows/Fonts/segoeui.ttf")) return 1;

    gl::Camera2D camera({0.f, 0.f}, {1280.f, 720.f});

    while (window.IsOpen()) {
        while (const auto event = window.PollEvents()) {}

        window.Clear();
        text.Draw(camera, font, "Hello, world!", {20.f, 20.f});
        window.Display();
    }
}
```

`Create` compiles the text shader. It needs a window to exist, and returns `false` with `[SHADER ERROR]` on `std::cerr` if it fails. Until it has succeeded nothing is drawn. One `TextRenderer` handles any number of fonts and sizes, so make one and share it.

## Draw or DrawCached

```cpp
// drawn now, one draw call
text.Draw(camera, font, "Score: 10", {20.f, 20.f});

// queued, nothing on screen yet
text.DrawCached(font, "Health", {20.f, 80.f}, 24.f);
text.DrawCached(font, "Ammo", {20.f, 120.f}, 24.f, gl::Color::Yellow);

// everything queued is drawn, in one draw call
text.Flush(camera);
```

| | `Draw` | `DrawCached` + `Flush` |
|---|---|---|
| Appears | immediately | at `Flush` |
| Draw calls | one per `Draw` | one per `Flush` |
| Use for | a few strings, or text that has to sit between other things you draw | many strings, such as a UI or labels |

Both cache glyphs and layouts, so "cached" only refers to the drawing being held back. The queue is emptied by `Flush`, so call `DrawCached` again every frame. The two modes do not disturb each other.

Later draws cover earlier ones. To put text above a panel, draw the panel first, then `Draw` or `Flush`. One `Flush` uses one camera, so world text and HUD text need a `Flush` each.

## Position and coordinates

`position` is the **top of the first line**, not the baseline. With the default left alignment it is the top left corner. Sizes and positions are in the camera's units, which are pixels when a [`Camera2D`](cameras.md) has the size of the window.

Text is laid out with y pointing down, as `Camera2D` does. It lies flat at z = 0 and would appear upside down through a `Camera3D`, so in a 3D program use a second `Camera2D` for on-screen text.

Text is always drawn on top: depth test and face culling are switched off while drawing and restored afterwards.

After resizing the window, resize the camera to match or the text will stretch:

```cpp
if (const auto* resized = event->GetIf<gl::Event::Resized>()) {
    camera.SetSize(resized->Size);
}
```

## Strings

- Text is **UTF-8**. Plain literals work when the source file is saved as UTF-8. Don't use `u8""` literals, in C++20 they are a different type.
- `\n` starts a new line. `\r` is ignored.
- `\t` is as wide as four spaces. It does not align to tab stops.
- Invalid bytes show as the replacement character.

## Styles

The short form takes a size and a color. The size defaults to **35** and the color to white. For anything more, pass a `gl::TextStyle`:

```cpp
gl::TextStyle style{
    .Size = 28.f,
    .FillColor = gl::Color::Yellow,
    .Align = gl::TextAlign::Center,
    .WrapWidth = 400.f
};

text.Draw(camera, font, "A long centered paragraph that wraps onto several lines", {640.f, 100.f}, style);
```

| Field | Default | Meaning |
|---|---|---|
| `Size` | `35.f` | Em size, like CSS `font-size` |
| `FillColor` | white | Text color, alpha is respected |
| `Align` | `Left` | `Left`, `Center` or `Right` |
| `WrapWidth` | `0.f` | Maximum line width, `0` for no wrapping |
| `LineSpacing` | `1.f` | Multiplier of the font's line height |
| `LetterSpacing` | `0.f` | Extra space between characters, camera units |
| `ShadowOffset` | `{0, 0}` | A shadow is drawn when this is not zero |
| `ShadowColor` | half transparent black | |

Designated initializers must follow the order in the table.

### Alignment

Alignment is relative to `position.x`, not to a box. `Left` starts each line there, `Center` centers each line on it, `Right` ends each line there. To center on screen, pass the middle of the screen as x.

### Wrapping

Lines break at spaces and tabs. A word wider than `WrapWidth` on its own is split between characters.

## Measuring

`Measure` returns the width of the widest line and the total height. It uses the same style as drawing, so pass the same one.

```cpp
const gl::Vector2f size = text.Measure(font, "Play", style);
```

The height counts full lines, so it includes room for descenders even when the text has none.

## Carets and mouse clicks

For editable text. Positions in the string are **byte** indices, which equal character positions for ASCII.

```cpp
// top of the caret placed before byte `index`
const gl::Vector2f top = text.GetCaretPosition(font, content, index, position, style);
const float height = font.GetLineHeight(style.Size);

// byte index closest to a point, in camera units
const std::size_t clicked = text.GetIndexAt(font, content, mouse, position, style);
```

Mouse positions from events are in window pixels. They match camera units only while the camera has the window's size, sits at the origin and has no zoom or rotation.

To show a [Textbox](widgets.md) with its caret, see [Drawing a textbox](widgets.md#drawing-a-textbox).

## Caching and performance

| Cached | Kept until |
|---|---|
| Glyph shapes, uploaded to the GPU on first use | `ClearCache` |
| String layouts (positions, kerning, wrapping) | up to 1024 per font, then that font's layouts are rebuilt as needed |

- Text that changes every frame, such as a timer, is fine. Only a new glyph costs an upload.
- Call `ClearCache()` after you stop using a font or reload it, to free its data. It also discards anything queued.
- The cost on the GPU grows with the number of pixels covered by text, more than with the number of strings.

## How it works

1. The font maps each character to a glyph, and the pen moves right by the glyph's width plus kerning.
2. The first time a glyph is used, its curves are uploaded and sorted into horizontal and vertical bands.
3. Each visible character becomes one rectangle.
4. For every pixel, the fragment shader casts a ray across the curves in its band to find whether it is inside the letter, and how much of an edge pixel is covered. This is Eric Lengyel's Slug method.

## Members

| Member | Description |
|---|---|
| `bool Create()` | `[[nodiscard]]`. Compile the shader, needs a window |
| `void Draw(camera, font, text, position, size = 35, color = White)` | Draw now |
| `void Draw(camera, font, text, position, style)` | Draw now with a `TextStyle` |
| `void DrawCached(font, text, position, size = 35, color = White)` | Queue |
| `void DrawCached(font, text, position, style)` | Queue with a `TextStyle` |
| `void Flush(camera)` | Draw and empty the queue |
| `Vector2f Measure(font, text, style = {})` | Width and height |
| `Vector2f GetCaretPosition(font, text, index, position, style = {})` | Top of the caret |
| `std::size_t GetIndexAt(font, text, point, position, style = {})` | Byte index nearest to a point |
| `void ClearCache()` | Free cached glyphs and layouts, empty the queue |

`TextRenderer` is move-only. It owns GPU resources, so declare it after the `Window`.

> [!WARNING]
> Drawing uses shader storage bindings **0, 1 and 2** and changes the current program and vertex array. Bind your own [SSBOs](ssbo-compute.md) on those bindings again after drawing text.

Text relies on the alpha blend function GLIM sets when the window is created. If you changed it with `glBlendFunc`, restore it before drawing text.

## Limits

- No shaping for Arabic or Indic scripts, no right-to-left text, no ligatures.
- No color emoji and no fallback to a second font.
- No hinting, so very small text is a little softer than native Windows text.
- One color per call. For several colors, make several calls and offset them with `Measure`.
