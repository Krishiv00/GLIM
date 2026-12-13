# Events

`PollEvents()` returns a `std::optional<gl::Event>`. Ask the event which type it is (SFML 3 model).

```cpp
while (const std::optional<gl::Event> event = window.PollEvents()) {
    if (const auto* key = event->GetIf<gl::Event::KeyPressed>()) {
        // key->Scancode ...
    }
}
```

## Reading an event

| Method | Description |
|---|---|
| `bool Is<T>() const` | `true` if the event is of type `T` |
| `const T* GetIf<T>() const` | Pointer to the event data if it is a `T`, otherwise `nullptr` |

`T` is a nested type from the table below, e.g. `gl::Event::Resized`. Use `Is<T>()` for events without data and `GetIf<T>()` when you need the fields.

```cpp
if (event->Is<gl::Event::FocusLost>()) paused = true;

if (const auto* wheel = event->GetIf<gl::Event::MouseWheelScrolled>()) {
    zoom += wheel->Delta.y * 0.1f;
}
```

## Event types

| Type | Fields | Sent when |
|---|---|---|
| `Closed` | none | The user tried to close the window. **Only with [`CaptureCloseEvent(true)`](#closing).** |
| `Resized` | `Size` (`Vector2u`) | The framebuffer size changed. The viewport is already updated. |
| `KeyPressed` | `Scancode`, `ModAlt`, `ModControl`, `ModShift`, `ModSystem` | A key went down, and repeatedly while held (see [key repeat](#key-repeat)) |
| `KeyReleased` | same as `KeyPressed` | A key was released |
| `TextEntered` | `Unicode` (`char32_t`) | A character was typed. Respects keyboard layout and shift. |
| `MouseButtonPressed` | `Button`, `Position` (`Vector2i`) | A mouse button went down |
| `MouseButtonReleased` | `Button`, `Position` | A mouse button was released |
| `MouseWheelScrolled` | `Delta` (`Vector2f`), `Position` | The wheel scrolled. `Delta.y` is vertical, positive when scrolling up/away. `Delta.x` is horizontal (tilt wheel, touchpad). |
| `MouseMoved` | `Position`, `Delta` (`Vector2i`) | The cursor moved. `Delta` is the change since the previous `MouseMoved`. |
| `Dropped` | `Files` (`std::vector<std::filesystem::path>`) | Files were dropped onto the window |
| `MouseEntered` / `MouseLeft` | none | The cursor entered / left the window |
| `FocusGained` / `FocusLost` | none | The window gained / lost focus |

Modifier fields are `true` while that modifier is held. `ModSystem` is the Windows / Super key.

## Closing

By default there is no `Closed` event: the close button makes `window.IsOpen()` return `false`. To handle it yourself (for example "save changes?"), turn it on:

```cpp
window.CaptureCloseEvent(true);

// in the event loop
if (event->Is<gl::Event::Closed>()) {
    if (!unsavedChanges) window.Close();
}
```

The window stays open until you call `Close()`. See [Window](window.md#closing).

## Resizing

The viewport is updated automatically. `Resized::Size` is the new framebuffer size, which is what cameras need:

```cpp
if (const auto* resized = event->GetIf<gl::Event::Resized>()) {
    camera.SetSize(gl::Vector2f(resized->Size));
}
```

While events are pending, only the latest size is kept, so a drag-resize sends one event per frame at most. A minimized window reports height `0`.

## Key presses

```cpp
if (const auto* key = event->GetIf<gl::Event::KeyPressed>()) {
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

Key list: [Keyboard and mouse](input.md#keys). For the state of a key at any moment, see [polled state](input.md).

### Key repeat

A held key sends repeated `KeyPressed` events by default. `SetKeyRepeatEnabled(false)` sends one per physical press:

```cpp
window.SetKeyRepeatEnabled(false);
```

`Keyboard::IsKeyPressed` is unaffected.

## Text input

`KeyPressed` reports keys, `TextEntered` reports characters (shift, caps lock and layout applied), which is what a text field wants:

```cpp
if (const auto* text = event->GetIf<gl::Event::TextEntered>()) {
    if (text->Unicode >= 32 && text->Unicode < 127) {
        typed += static_cast<char>(text->Unicode);
    }
}
```

For a ready-made editing state machine see the [Textbox widget](widgets.md).

## Mouse events

```cpp
if (const auto* press = event->GetIf<gl::Event::MouseButtonPressed>()) {
    if (press->Button == gl::Mouse::Button::Left) shoot(press->Position);
}

if (const auto* moved = event->GetIf<gl::Event::MouseMoved>()) {
    yaw += moved->Delta.x * sensitivity;
    pitch -= moved->Delta.y * sensitivity;
}
```

Positions are window pixels, `(0, 0)` at the top-left.

`MouseMoved::Delta` is measured against the last known cursor position. `gl::Mouse::SetPosition` updates that reference too, so re-centring the cursor doesn't produce a fake delta.

## File drop

```cpp
if (const auto* drop = event->GetIf<gl::Event::Dropped>()) {
    for (const std::filesystem::path& file : drop->Files) {
        // full path of a dropped file
    }
}
```
