# Events

Events tell you that something happened: a key was pressed, the window was resized, the mouse moved. GLIM follows the SFML 3 model: `PollEvents()` returns a `std::optional<gl::Event>`, and you ask the event which type it is.

```cpp
while (const std::optional<gl::Event> event = window.PollEvents()) {
    if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
        // key->Scancode ...
    }
}
```

## Reading an event

| Method | Description |
|---|---|
| `bool is<T>() const` | `true` if the event is of type `T` |
| `const T* getIf<T>() const` | Pointer to the event data if it is a `T`, otherwise `nullptr` |

`T` is one of the nested types listed below, for example `gl::Event::Resized`. Use `is<T>()` for events without data, and `getIf<T>()` when you need the fields.

```cpp
if (event->is<gl::Event::FocusLost>()) paused = true;

if (const auto* wheel = event->getIf<gl::Event::MouseWheelScrolled>()) {
    zoom += wheel->Delta * 0.1f;
}
```

## Event types

| Type | Fields | Sent when |
|---|---|---|
| `Resized` | `Size` (`Vector2u`) | The framebuffer size changed. The OpenGL viewport is already updated. |
| `KeyPressed` | `Scancode`, `ModAlt`, `ModControl`, `ModShift`, `ModSystem` | A key went down, and repeatedly while held (see [key repeat](#key-repeat)) |
| `KeyReleased` | same as `KeyPressed` | A key was released |
| `TextEntered` | `Unicode` (`char32_t`) | The user typed a character. Respects keyboard layout and shift. |
| `MouseButtonPressed` | `Button`, `Position` (`Vector2i`) | A mouse button went down |
| `MouseButtonReleased` | `Button`, `Position` | A mouse button was released |
| `MouseWheelScrolled` | `Delta` (`float`), `Position` | The wheel scrolled. `Delta` is positive when scrolling up/away. |
| `MouseMoved` | `Position`, `Delta` (`Vector2i`) | The cursor moved. `Delta` is the change since the previous `MouseMoved`. |
| `Dropped` | `Files` (`std::vector<std::filesystem::path>`) | One or more files were dropped onto the window |
| `MouseEntered` | none | The cursor entered the window |
| `MouseLeft` | none | The cursor left the window |
| `FocusGained` | none | The window became active |
| `FocusLost` | none | The window lost focus |

Modifier fields are `true` while that modifier is held. `ModSystem` is the Windows / Super / Command key.

> [!NOTE]
> There is no `Closed` event. When the user clicks the close button, `window.IsOpen()` becomes `false` on its own. To intercept closing (for example to ask "save changes?"), register a callback through [raw GLFW access](window.md#raw-glfw-access) with `glfwSetWindowCloseCallback`, and call `glfwSetWindowShouldClose(window, GLFW_FALSE)` inside it to cancel.

## Resizing

The OpenGL viewport is updated automatically. `Resized::Size` is the new framebuffer size, which is what cameras need:

```cpp
if (const auto* resized = event->getIf<gl::Event::Resized>()) {
    camera.SetSize(gl::Vector2f(resized->Size));
}
```

A minimized window reports a height of `0`.

## Key presses

```cpp
if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
    if (key->Scancode == gl::Keyboard::Scancode::Escape) {
        window.Close();
    }

    else if (key->Scancode == gl::Keyboard::Scancode::F11) {
        window.ToggleFullscreen();
    }

    else if (key->Scancode == gl::Keyboard::Scancode::S) {
        if (key->ModControl) save();
    }
}
```

The full key list is on [Keyboard and mouse](input.md#keys). For the state of a key at any moment, see [polled state](input.md).

### Key repeat

A held key produces repeated `KeyPressed` events by default. `SetKeyRepeatEnabled(false)` makes each physical press send one event:

```cpp
window.SetKeyRepeatEnabled(false);
```

`Keyboard::IsKeyPressed` is not affected either way.

## Text input

`KeyPressed` reports *keys*; `TextEntered` reports *characters*, which is what a text box wants (it knows about shift, caps lock and the keyboard layout):

```cpp
if (const auto* text = event->getIf<gl::Event::TextEntered>()) {
    if (text->Unicode >= 32 && text->Unicode < 127) {
        typed += static_cast<char>(text->Unicode);
    }
}
```

For a ready-made editing state machine (cursor, selection, word jumps) see the [Textbox widget](widgets.md).

## Mouse events

```cpp
if (const auto* press = event->getIf<gl::Event::MouseButtonPressed>()) {
    if (press->Button == gl::Mouse::Button::Left) shoot(press->Position);
}

if (const auto* moved = event->getIf<gl::Event::MouseMoved>()) {
    yaw += moved->Delta.x * sensitivity;
    pitch -= moved->Delta.y * sensitivity;
}
```

Positions are in window coordinates in pixels, with `(0, 0)` at the top-left of the window.

`MouseMoved::Delta` is computed against the last known cursor position. If you re-centre the cursor with `gl::Mouse::SetPosition`, GLIM updates that reference too, so recentering does not produce a fake delta. This is what [mouse look](cameras.md#mouse-look) relies on.

## File drop

```cpp
if (const auto* drop = event->getIf<gl::Event::Dropped>()) {
    for (const std::filesystem::path& file : drop->Files) {
        // file is the full path of a dropped file
    }
}
```
