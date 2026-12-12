# Keyboard and mouse

`gl::Keyboard` and `gl::Mouse` give you the **current state** of input at any moment, without waiting for an event. They are static classes: no objects to create.

```cpp
if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::W)) {
    moveForward();
}

if (gl::Mouse::IsButtonPressed(gl::Mouse::Button::Left)) {
    shoot();
}
```

> [!WARNING]
> The polled state is updated while events are processed. If you do not drain `window.PollEvents()` every frame, `IsKeyPressed` and `IsButtonPressed` return stale values.

## Polling vs events

| Use | For | Example |
|---|---|---|
| **Polled state** (`IsKeyPressed`) | Things that continue while a key is held | Walking, steering, charging |
| **Events** (`KeyPressed`, `MouseButtonPressed`) | Things that happen once per press | Jump, toggle menu, shoot a single shot |

## Keyboard

```cpp
static bool Keyboard::IsKeyPressed(Keyboard::Scancode key);
```

### Keys

`gl::Keyboard::Scancode` is an `enum class` whose values are the GLFW key tokens (so they refer to the *key*, named for a US layout, not to the character it types).

| Group | Names |
|---|---|
| Letters | `A` ... `Z` |
| Digits | `Num0` ... `Num9` |
| Function keys | `F1` ... `F25` |
| Arrows | `Left`, `Right`, `Up`, `Down` |
| Editing | `Space`, `Enter`, `Tab`, `Backspace`, `Delete`, `Insert`, `Escape` |
| Navigation | `Home`, `End`, `PageUp`, `PageDown` |
| Modifiers | `LShift`, `RShift`, `LControl`, `RControl`, `LAlt`, `RAlt`, `LSuper`, `RSuper`, `Menu` |
| Locks and misc | `CapsLock`, `ScrollLock`, `NumLock`, `PrintScreen`, `Pause` |
| Punctuation | `Apostrophe`, `Comma`, `Minus`, `Period`, `Slash`, `Semicolon`, `Equal`, `LeftBracket`, `Backslash`, `RightBracket`, `GraveAccent`, `World1`, `World2` |
| Numpad | `KP0` ... `KP9`, `KPDecimal`, `KPDivide`, `KPMultiply`, `KPSubtract`, `KPAdd`, `KPEnter`, `KPEqual` |

For shift / ctrl / alt as part of a shortcut, the `KeyPressed` event already carries `ModShift`, `ModControl`, `ModAlt` and `ModSystem`, so you don't have to poll the modifier keys separately.

## Mouse

```cpp
static bool Mouse::IsButtonPressed(Mouse::Button button);
static Vector2i Mouse::GetPosition(GLFWwindow* window);
static void Mouse::SetPosition(GLFWwindow* window, Vector2i position);
```

| `gl::Mouse::Button` | |
|---|---|
| `Left`, `Right`, `Middle` | The three main buttons |
| `Button4` ... `Button8` | Extra buttons |

Pass your `Window` wherever a `GLFWwindow*` is expected. It converts implicitly:

```cpp
gl::Vector2i pos = gl::Mouse::GetPosition(window);          // pixels from the window's top-left
gl::Mouse::SetPosition(window, gl::Vector2i(640, 360));     // move the cursor
```

`SetPosition` also updates the reference point for `MouseMoved::Delta`, so warping the cursor to the window centre every frame does not create a fake delta. For mouse look, use [`SetMouseCaptured`](cameras.md#mouse-look) instead.

### Converting to world coordinates (2D)

With a `Camera2D` whose size matches the window and no rotation, window pixels map to world positions around the camera's centre:

```cpp
gl::Vector2f screen(gl::Mouse::GetPosition(window));
gl::Vector2f world = camera.GetCenter() + (screen - camera.GetSize() / 2.f) / camera.GetZoom();
```

With a rotated camera you would also need to undo the rotation.

### Scroll wheel

The wheel is only available as an event, `MouseWheelScrolled`. See [Events](events.md#mouse-events).

## Quick reference

| Call | Returns |
|---|---|
| `Keyboard::IsKeyPressed(Scancode)` | `bool`, key currently held |
| `Mouse::IsButtonPressed(Button)` | `bool`, button currently held |
| `Mouse::GetPosition(window)` | `Vector2i`, cursor in window pixels |
| `Mouse::SetPosition(window, pos)` | moves the cursor |
