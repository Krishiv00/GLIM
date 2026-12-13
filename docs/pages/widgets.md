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

The box has no drawing. Render the text, caret and selection yourself from `GetString()`, `GetCursorPosition()` and `GetSelection()`.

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
