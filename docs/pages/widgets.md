# Widgets and clipboard

GLIM is growing a set of quick, ready-to-use widgets so you can build tools without bringing in a GUI library. At the moment there is one: `Textbox`. Widgets are **logic only**: they hold state and react to events, and leave drawing to you.

```cpp
#include "GLIM/Widgets/Textbox.hpp"     // widgets have no umbrella header yet
```

## Textbox

A single-line text editing state machine with a cursor, selection and the keyboard shortcuts people expect. Feed it events, read the string.

```cpp
gl::Widgets::Textbox textbox;

while (const std::optional<gl::Event> event = window.PollEvents()) {
    textbox.HandleEvent(*event);
}

const std::string& text = textbox.GetString();
```

`HandleEvent` reacts to `KeyPressed` and `TextEntered` events and ignores the rest, so you can pass every event to it. Only route events to the box that has focus.

### What it handles

| Input | Behaviour |
|---|---|
| Typing | Inserts characters at the cursor (ASCII printable characters) |
| <kbd>Backspace</kbd> / <kbd>Delete</kbd> | Delete left / right. With <kbd>Ctrl</kbd>: delete a whole word. Delete the selection if there is one. |
| <kbd>Left</kbd> / <kbd>Right</kbd> | Move the cursor. <kbd>Ctrl</kbd> jumps by word, <kbd>Shift</kbd> extends the selection. |
| <kbd>Home</kbd> / <kbd>End</kbd> | Start / end of the text (with <kbd>Shift</kbd>, selecting) |
| <kbd>Ctrl</kbd>+<kbd>A</kbd> | Select all |
| Typing over a selection | Replaces it |
| Typing `(`, `[`, `{`, `"` or `'` | Inserts the matching closing character and typing it again steps over it. With a selection, **wraps** the selection instead. |

The bracket and quote behaviour is code-editor style, which is handy for command or script inputs.

### Clipboard shortcuts are wired by you

`Copy()`, `Cut()` and `Paste()` exist but are not tied to <kbd>Ctrl</kbd>+<kbd>C/X/V</kbd> automatically:

```cpp
if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
    if (key->ModControl) {
        if (key->Scancode == gl::Keyboard::Scancode::C) textbox.Copy();
        if (key->Scancode == gl::Keyboard::Scancode::X) textbox.Cut();
        if (key->Scancode == gl::Keyboard::Scancode::V) textbox.Paste(gl::Clipboard::GetString());
    }

    if (key->Scancode == gl::Keyboard::Scancode::Enter) submit(textbox.GetString());
}
textbox.HandleEvent(*event);
```

<kbd>Enter</kbd> is not handled by the box (it is a single-line field), so check for it yourself.

### Members

| Member | Description |
|---|---|
| `void HandleEvent(const gl::Event&)` | Process a `KeyPressed` or `TextEntered` event |
| `const std::string& GetString() const` | The full text |
| `std::string GetSelected() const` | The selected text (empty if none) |
| `std::pair<std::size_t, std::size_t> GetSelection() const` | The selection range as a pair of positions in the text |
| `std::size_t GetCursorPosition() const noexcept` | The cursor position in the text |
| `void Copy() const` | Copy the selection to the system clipboard |
| `void Cut()` | Copy the selection and delete it |
| `void Paste(const std::string&)` | Insert text at the cursor (replacing a selection) |
| `void Clear()` | Remove all text |

### Current limits

- Input is ASCII. Non-ASCII characters are not inserted correctly.
- The box holds state only. Drawing the text, caret and selection is up to you, using `GetString()`, `GetCursorPosition()` and `GetSelection()`.

## Clipboard

System clipboard access as plain functions:

```cpp
gl::Clipboard::CopyString("hello");
std::string pasted = gl::Clipboard::GetString();
```

| Function | Description |
|---|---|
| `bool CopyString(const std::string&)` | Put text on the clipboard. Returns `false` on failure. |
| `std::string GetString()` | Current clipboard text, empty if none or unavailable |

Platform notes: Windows uses the native clipboard API (Unicode text). macOS uses `pbcopy` / `pbpaste`. Linux uses `xclip` or `xsel`, so one of them must be installed.
