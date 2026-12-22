# Widgets and clipboard

Ready-made widgets for building tools without a GUI library. Currently one: `Textbox`. Widgets are **logic only**: they hold state and react to events, drawing is up to you.

```cpp
#include "GLIM/Widgets/Textbox.hpp"     // widgets have no umbrella header yet
```

## Textbox

Single-line text editing state machine with cursor, selection and the usual shortcuts. Feed it events, read the string.

```cpp
gl::Widgets::Textbox textbox;

while (const std::optional<gl::Event> event = window.PollEvents()) {
    textbox.HandleEvent(*event);
}

const std::string& text = textbox.GetString();
```

`HandleEvent` reacts to `KeyPressed` and `TextEntered` and ignores everything else, so every event can be passed in. Only route events to the box that has focus.

### Behaviour

| Input | Result |
|---|---|
| Typing | Inserts printable ASCII at the cursor. Other characters are ignored. |
| <kbd>Backspace</kbd> / <kbd>Delete</kbd> | Delete left / right. <kbd>Ctrl</kbd>: a whole word. Deletes the selection if there is one. |
| <kbd>Left</kbd> / <kbd>Right</kbd> | Move the cursor. <kbd>Ctrl</kbd> jumps by word, <kbd>Shift</kbd> extends the selection. |
| <kbd>Home</kbd> / <kbd>End</kbd> | Start / end of the text (with <kbd>Shift</kbd>: select) |
| Typing over a selection | Replaces it |
| Typing `(`, `[`, `{`, `"` or `'` | Inserts the closing character too. Typing it again steps over it. With a selection, **wraps** the selection instead. |

The bracket and quote behaviour is code-editor style, handy for command or script inputs.

Not handled by the box: <kbd>Enter</kbd> (single-line field), select all, and the clipboard shortcuts below.

### Clipboard shortcuts

`Copy()`, `Cut()` and `Paste()` are not tied to <kbd>Ctrl</kbd>+<kbd>C/X/V</kbd>. Wire them yourself:

```cpp
if (const auto* key = event->GetIf<gl::Event::KeyPressed>()) {
    if (key->ModControl) {
        if (key->Scancode == gl::Keyboard::Scancode::C) textbox.Copy();
        if (key->Scancode == gl::Keyboard::Scancode::X) textbox.Cut();
        if (key->Scancode == gl::Keyboard::Scancode::V) textbox.Paste(gl::Clipboard::GetString());
    }

    if (key->Scancode == gl::Keyboard::Scancode::Enter) submit(textbox.GetString());
}
textbox.HandleEvent(*event);
```

### Members

| Member | Description |
|---|---|
| `void HandleEvent(const gl::Event&)` | Process a `KeyPressed` or `TextEntered` event |
| `const std::string& GetString() const` | The full text |
| `std::string GetSelected() const` | The selected text (empty if none) |
| `std::pair<std::size_t, std::size_t> GetSelection() const` | Selection range as positions in the text |
| `std::size_t GetCursorPosition() const noexcept` | Cursor position in the text |
| `void Copy() const` | Copy the selection to the clipboard |
| `void Cut()` | Copy the selection and delete it |
| `void Paste(const std::string&)` | Insert text at the cursor (replaces a selection) |
| `void Clear()` | Remove all text |

### Drawing a textbox

The box has no drawing. Render the string with [`TextRenderer`](text.md), and draw the caret and selection yourself from `GetCursorPosition()` and `GetSelection()`. This program draws the text, a caret and an underline below the selection:

```cpp
#include "GLIM/Graphics.hpp"
#include "GLIM/Widgets/Textbox.hpp"

int main() {
    gl::Window window(800, 200, "Textbox", gl::Mode::Mode2D);

    gl::TextRenderer text;
    gl::Font font;
    if (!text.Create() || !font.LoadFromFile("C:/Windows/Fonts/segoeui.ttf")) return 1;

    gl::Shader lineShader(
        R"(
            #version 460 core
            layout(location = 0) in vec2 a_Position;
            uniform mat4 u_Camera;
            void main() { gl_Position = u_Camera * vec4(a_Position, 0.0, 1.0); }
        )",
        R"(
            #version 460 core
            out vec4 FragColor;
            void main() { FragColor = vec4(1.0); }
        )"
    );

    gl::VertexArray lines(gl::PrimitiveType::Lines);
    lines.PushLayout<float>(2);

    gl::Camera2D camera({0.f, 0.f}, {800.f, 200.f});
    gl::Widgets::Textbox textbox;

    const gl::Vector2f position{20.f, 60.f};
    const gl::TextStyle style{.Size = 35.f};

    while (window.IsOpen()) {
        while (const auto event = window.PollEvents()) {
            textbox.HandleEvent(*event);
        }

        const std::string& content = textbox.GetString();

        const gl::Vector2f caret = text.GetCaretPosition(font, content, textbox.GetCursorPosition(), position, style);
        const float height = font.GetLineHeight(style.Size);

        lines.Clear();
        lines.Append(caret.x, caret.y, caret.x, caret.y + height);

        const auto [start, end] = textbox.GetSelection();

        if (start != end) {
            const gl::Vector2f from = text.GetCaretPosition(font, content, start, position, style);
            const gl::Vector2f to = text.GetCaretPosition(font, content, end, position, style);

            lines.Append(from.x, from.y + height, to.x, to.y + height);
        }

        window.Clear();

        text.Draw(camera, font, content, position, style);

        lineShader.SetUniform("u_Camera", camera);
        lines.Draw();

        window.Display();
    }
}
```

The box is single-line and does not scroll, so long text runs past the edge of the window.

## Clipboard

System clipboard as plain functions. **Windows only** (native clipboard API, Unicode text).

```cpp
gl::Clipboard::CopyString("hello");
std::string pasted = gl::Clipboard::GetString();
```

| Function | Description |
|---|---|
| `bool CopyString(const std::string&)` | Put text on the clipboard. `false` on failure; the existing clipboard content is kept in that case. |
| `std::string GetString()` | Clipboard text, empty if none or unavailable |
