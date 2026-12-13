# Your first window

The structure every GLIM program shares. For complete code, see the [empty window boilerplate](bp-window.md).

## 1. Create the window

```cpp
#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "My App", gl::Mode::Mode3D);
}
```

Arguments: size in pixels, title, [`Mode`](window.md#modes). Creating the window also creates the OpenGL 4.6 core context, loads OpenGL with GLEW and centres the window on the primary monitor.

- `Mode2D`: depth test and face culling off. Draw order decides what is on top.
- `Mode3D`: depth test and back-face culling on.

Alpha blending is on in both.

> [!WARNING]
> Create the window **before** any other GLIM object that owns GPU resources (`Shader`, `VertexArray`, `Texture`, ...) and destroy it **last**. Declare it first in `main`.

## 2. The loop

```cpp
while (window.IsOpen()) {
    // 1. events
    // 2. update
    // 3. draw
}
```

`IsOpen()` turns `false` when the user clicks the close button or you call `window.Close()`. To get a `Closed` event instead, see [`CaptureCloseEvent`](window.md#closing).

## 3. Events

```cpp
while (const std::optional<gl::Event> event = window.PollEvents()) {
    if (const auto* key = event->GetIf<gl::Event::KeyPressed>()) {
        if (key->Scancode == gl::Keyboard::Scancode::Escape) window.Close();
    }

    if (const auto* resized = event->GetIf<gl::Event::Resized>()) {
        // resized->Size is the new framebuffer size
    }
}
```

`PollEvents()` returns one event at a time until the queue is empty, so the inner `while` drains it every frame. `GetIf<T>()` returns a pointer to the event data if the event is a `T`, otherwise `nullptr`. All event types: [Events](events.md).

> [!NOTE]
> `Keyboard::IsKeyPressed()` and `Mouse::IsButtonPressed()` update while events are polled. Drain `PollEvents()` every frame, even if you ignore the events, or polled input goes stale.

## 4. Update

Scale anything that changes over time by the delta time, so it runs the same at any framerate:

```cpp
gl::Clock clock;                 // before the loop

while (window.IsOpen()) {
    const float dt = clock.Restart();   // seconds since the last frame
    position += velocity * dt;
}
```

## 5. Draw

```cpp
window.Clear(gl::Color(0.1f, 0.1f, 0.15f));  // colour + depth buffers
// bind a shader, set uniforms, draw vertex arrays...
window.Display();                            // swap buffers
```

`Clear()` without arguments clears to black. `Display()` presents the frame and waits for the frame time set with `SetFramerateLimit()`, if any.

## 6. Add something to draw

Continue with the [2D triangle boilerplate](bp-2d.md) (shader, `VertexArray`, `Camera2D`) or the [3D scene boilerplate](bp-3d.md) (free-fly camera, spinning cube).

## Frame order cheat sheet

```text
dt = clock.Restart()
PollEvents loop        -> react to events
poll input             -> Keyboard / Mouse state, move things by dt
Clear
Use shader, set uniforms, Draw vertex arrays
Display
```
