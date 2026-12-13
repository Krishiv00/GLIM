# GLIM Documentation

GLIM is a C++20 framework that wraps the boring parts of OpenGL (windows, shaders, buffers, textures, cameras, input) in small objects with an [SFML-style](from-sfml.md) API. It does **not** hide OpenGL. Every object exposes its raw handle, so you can mix GLIM and plain `gl*` calls in the same program whenever you need something GLIM doesn't provide.

```cpp
#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "Hello GLIM", gl::Mode::Mode3D);

    while (window.IsOpen()) {
        while (const auto event = window.PollEvents()) { /* handle events */ }

        window.Clear(gl::Color(0.1f, 0.1f, 0.15f));
        // draw
        window.Display();
    }
}
```

## How these docs are organised

| If you want to... | Go to |
|---|---|
| Get a project compiling and linking | [Installation and linking](installation.md) |
| Understand the main loop step by step | [Your first window](first-window.md) |
| Learn the conventions every class follows | [Core concepts](concepts.md) |
| Start from working code | [Copy-paste boilerplate](bp-window.md): [empty window](bp-window.md), [2D triangle](bp-2d.md), [3D scene with a free-fly camera and a cube](bp-3d.md), [GPU cloth simulation](bp-cloth.md) |
| Look up a class | The **System**, **Graphics** and **Extras** sections in the sidebar |
| Use a raw OpenGL feature GLIM doesn't wrap | [Using raw OpenGL](raw-opengl.md) |
| Port SFML code | [Coming from SFML](from-sfml.md) |
| Fix something that renders wrong | [Troubleshooting](troubleshooting.md) |

New to GLIM? Read **Installation**, **Your first window** and **Core concepts**, then copy a boilerplate and start changing it.

## What GLIM gives you

- **Window and context** in one line: OpenGL 4.6 core context, GLEW initialised, depth test and culling configured for 2D or 3D, vsync, framerate limit, fullscreen toggle.
- **Events and input** with the same shape as SFML 3: `std::optional<Event>` from `PollEvents()`, typed events checked with `getIf<T>()`, plus polled `Keyboard` / `Mouse` state.
- **Shaders** loaded from files with a typed `SetUniform` and cached uniform locations. Compute shaders are supported too.
- **VertexArray**: declare the layout once, append vertices, draw. No manual strides or attribute pointers.
- **Cameras** that produce a view-projection matrix: `Camera2D` (pixel coordinates) and `Camera3D` (first-person style, plug and play).
- **Textures, cubemaps, render targets, SSBOs** for the common GPU resources.
- **Vectors, colors, clocks, a profiler, shapes with collision tests, audio and a text-input widget.**

## What GLIM leaves to you

GLIM is a convenience layer over OpenGL, not an environment. These are things it doesn't wrap, and all of them remain available through plain OpenGL in the same program:

- It is not a scene graph, renderer or engine. You decide what to draw and in what order.
- There is no `Drawable` / `draw()` model like SFML. You bind a shader, set uniforms and draw a `VertexArray`.
- There is no text or font rendering and no GUI toolkit. The [Textbox widget](widgets.md) only handles input logic.
- One window per program.

## Conventions used in these docs

- Everything lives in the `gl` namespace.
- Method names are `PascalCase`.
- Code blocks have a **Copy** button. Full programs are on the boilerplate pages.
- Blockquote callouts mark things that commonly trip people up:

> [!NOTE]
> A note adds context.

> [!WARNING]
> A warning marks something that crashes or silently renders nothing.
