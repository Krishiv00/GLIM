# GLIM

**An OpenGL framework for C++ with an SFML-style API, without taking OpenGL away from you.**

GLIM exists because SFML is wonderful to use but stops where OpenGL starts: no real 3D, no custom vertex formats, no compute shaders, and no clean way to drop down to raw OpenGL when you need to. Raw OpenGL has the opposite problem: hundreds of lines of setup before the first triangle.

GLIM sits in between. It wraps the repetitive parts (window, context, shaders, buffers, textures, cameras, input) in small objects that look and feel like SFML, and **leaves every raw handle exposed**. It is a layer that holds your hand, not an environment you have to work inside: anything GLIM doesn't wrap is still plain OpenGL, in the same program.

```cpp
#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "Hello GLIM", gl::Mode::Mode3D);

    while (window.IsOpen()) {
        while (const std::optional<gl::Event> event = window.PollEvents()) {
            if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
                if (key->Scancode == gl::Keyboard::Scancode::Escape) {
                    window.Close();
                }
            }
        }

        window.Clear(gl::Color(0.1f, 0.1f, 0.15f));
        window.Display();
    }
}
```

## Documentation

**[Read the documentation](https://krishiv00.github.io/GLIM/)**.

It covers installation, a guided first window, every class, an SFML migration table and troubleshooting, plus single-file starters you can copy:

| Starter | |
|---|---|
| Empty window | [examples/window.cpp](examples/window.cpp) |
| 2D triangle with a pannable camera | [examples/triangle2d.cpp](examples/triangle2d.cpp) |
| 3D scene: free-fly camera and a spinning cube | [examples/cube3d.cpp](examples/cube3d.cpp) |
| GPU cloth: a compute shader simulation you can push and pull | [examples/cloth.cpp](examples/cloth.cpp) |

## Why GLIM

- **SFML-shaped.** `PollEvents()`, `getIf<Event::KeyPressed>()`, `Keyboard::IsKeyPressed`, `Clock`, `Vector2f`, `Color`: if you know SFML 3 you already know the shape of the API.
- **OpenGL stays reachable.** Every GPU object has `GetId()`, and `Window` converts to `GLFWwindow*`. Mix GLIM and raw `gl*` calls freely.
- **Real 3D, plug and play.** `Mode3D` sets up depth testing and culling, and `Camera3D` is a ready first-person camera.
- **Fully programmable.** Your own vertex layouts, GLSL shaders (from strings or files), compute shaders, SSBOs, render targets.
- **Quick-to-use widgets** (a text-input widget so far) as an alternative to pulling in a GUI library for tools.
- **Everything in the box for small projects:** shape collision tests, audio (WAV and MP3), clipboard, clock and FPS profiler.

## Requirements

- Windows with a MinGW-w64 C++20 compiler (posix threads), GNU make and [CMake](https://cmake.org) 3.18+
- A GPU and driver with OpenGL **4.6** (macOS is not supported)

Nothing else to install: run `make` in the GLIM folder and it downloads and builds GLFW, GLEW, GLM, stb_image, minimp3 and OpenAL into GLIM's own libraries. Then link only `-lglim-graphics -lglim-system` (and `audio` / `widgets` if you use them).

Build and linking instructions: [Installation and linking](https://krishiv00.github.io/GLIM/installation).
