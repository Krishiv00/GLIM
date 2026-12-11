# Your first window

This page walks through the structure every GLIM program shares. If you'd rather start from complete code, jump to the [empty window boilerplate](bp-window.md).

## 1. Create the window

```cpp
#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "My App", gl::Mode::Mode3D);
}
```

The constructor takes the size in pixels, a title, and a [`Mode`](window.md#modes). Creating the window also creates the OpenGL 4.6 core context, loads OpenGL functions with GLEW and centres the window on the primary monitor.

The mode only changes a few OpenGL defaults:

- `gl::Mode::Mode2D`: depth test and face culling off. Draw order decides what is on top.
- `gl::Mode::Mode3D`: depth test and back-face culling on, and the mouse cursor hidden.

Alpha blending is on in both modes.

> [!WARNING]
> Create the window **before** any other GLIM object that owns GPU resources (`Shader`, `VertexArray`, `Texture`, ...) and let it be destroyed **last**. Declaring it first in `main` does exactly that.

## 2. The loop

```cpp
while (window.IsOpen()) {
    // 1. events
    // 2. update
    // 3. draw
}
```

`IsOpen()` becomes `false` when the user clicks the close button or you call `window.Close()`. There is no separate "closed" event.

## 3. Events

```cpp
while (const std::optional<gl::Event> event = window.PollEvents()) {
    if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
        if (key->Scancode == gl::Keyboard::Scancode::Escape) window.Close();
    }

    if (const auto* resized = event->getIf<gl::Event::Resized>()) {
        // resized->Size is the new framebuffer size
    }
}
```

`PollEvents()` returns one event at a time until the queue is empty. The inner `while` drains the queue every frame. `getIf<T>()` returns a pointer to the event data if the event is of type `T`, otherwise `nullptr`. See [Events](events.md) for every event type.

> [!NOTE]
> `gl::Keyboard::IsKeyPressed()` and `gl::Mouse::IsButtonPressed()` are updated while events are polled. Always drain `PollEvents()` once per frame, even if you don't care about events, or polled input goes stale.

## 4. Update

Anything that changes with time uses a delta time so it runs the same at any framerate:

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

`Clear()` with no arguments clears to black. `Display()` presents the frame and, if you set a limit with `SetFramerateLimit()`, waits to hit the target frame time.

## 6. Add something to draw

Continue with the [2D triangle boilerplate](bp-2d.md) (shader, `VertexArray`, `Camera2D`) or the [3D scene boilerplate](bp-3d.md) (free-fly camera with a spinning cube). Each one explains the new parts below the code.

## Frame order cheat sheet

```text
dt = clock.Restart()
PollEvents loop        -> react to events
poll input             -> Keyboard / Mouse state, move things by dt
Clear
Use shader, set uniforms, Draw vertex arrays
Display
```
