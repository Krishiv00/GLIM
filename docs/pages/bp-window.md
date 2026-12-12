# Boilerplate: empty window

The smallest useful GLIM program. It opens a window, closes on <kbd>Esc</kbd>, and shows the FPS in the title bar. Use it as the starting point for anything.

**Source:** `examples/window.cpp`

```cpp
// GLIM - Empty window
// The smallest useful program: opens a window, handles events, shows FPS in the title.

#include "GLIM/Graphics.hpp"

int main() {
    // The window owns the OpenGL context. Create it first so it is destroyed last.
    gl::Window window(1280, 720, "GLIM - Empty Window", gl::Mode::Mode2D);

    gl::Profiler profiler(0.5f); // refresh the FPS number every half second

    while (window.IsOpen()) {
        // 1. handle events (window handles close event itself)
        while (const std::optional<gl::Event> event = window.PollEvents()) {
            if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
                if (key->Scancode == gl::Keyboard::Scancode::Escape) {
                    window.Close();
                }
            }
        }

        // 2. update
        if (profiler.Tick()) {
            window.SetMetadata("FPS: " + std::to_string(profiler.GetAverageFPS()));
        }

        // 3. draw
        window.Clear(gl::Color(0.08f, 0.09f, 0.12f));

        // ... your drawing goes here ...

        window.Display();
    }
}
```

## Build and run

See [Installation and linking](installation.md) for the full flags. After running `make` in the GLIM folder, with MinGW:

```bash
g++ -std=c++20 examples/window.cpp -o window.exe -IC:/GLIM/include -LC:/GLIM/lib -lglim-graphics -lglim-system
```

(Adjust `C:/GLIM` to where GLIM is, and keep `C:/GLIM/bin` on your `PATH` so the DLLs are found when you run it.)

## What each part does

| Code | Explanation |
|---|---|
| `gl::Window window(...)` | Opens the window and OpenGL context. Declared first so it is destroyed last. |
| `while (window.IsOpen())` | The main loop. Ends when the user closes the window or `Close()` is called. |
| `PollEvents()` inner loop | Drains all pending events. Also updates `gl::Keyboard` and `gl::Mouse` polled state. |
| `profiler.Tick()` | Call once per frame. Returns `true` every interval (here 0.5 s) when a new FPS value is ready. |
| `window.Clear(color)` | Clears the colour and depth buffers. |
| `window.Display()` | Swaps buffers and applies the framerate limit if one is set. |

## Next steps

- Draw something: [2D triangle](bp-2d.md) or [3D scene](bp-3d.md).
- React to input: [Events](events.md) and [Keyboard and mouse](input.md).
