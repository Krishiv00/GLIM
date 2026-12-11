# Boilerplate: 2D triangle

A colored triangle in pixel coordinates, with a `Camera2D`. It shows the full 2D drawing path: window, shader, vertex array, camera, draw.

**Source:** `examples/triangle2d.cpp`, a single file. The shaders are embedded as strings.

```cpp
// GLIM - 2D triangle
// Draws a colored triangle in pixel coordinates using Camera2D.

#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "GLIM - 2D Triangle", gl::Mode::Mode2D);

    gl::Shader shader(
        // vertex shader code
        R"(
            #version 460 core

            layout(location = 0) in vec2 a_Position;
            layout(location = 1) in vec3 a_Color;

            uniform mat4 u_Camera;

            out vec3 v_Color;

            void main() {
                v_Color = a_Color;
                gl_Position = u_Camera * vec4(a_Position, 0.0, 1.0);
            }
        )",

        // fragment shader code
        R"(
            #version 460 core

            in vec3 v_Color;

            out vec4 FragColor;

            void main() {
                FragColor = vec4(v_Color, 1.0);
            }
        )"
    );

    gl::VertexArray triangle(gl::PrimitiveType::Triangles);
    triangle.PushLayout<float>(2); // position: vec2
    triangle.PushLayout<float>(3); // color: vec3

    triangle.Append(
        640.f, 140.f, 1.f, 0.f, 0.f, // top - red
        440.f, 540.f, 0.f, 1.f, 0.f, // left - green
        840.f, 540.f, 0.f, 0.f, 1.f  // right - blue
    );

    gl::Camera2D camera(gl::Vector2f(), gl::Vector2f(window.GetSize()));

    while (window.IsOpen()) {
        while (const std::optional<gl::Event> event = window.PollEvents()) {
            if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
                if (key->Scancode == gl::Keyboard::Scancode::Escape) {
                    window.Close();
                }
            }

            // keep the visible area in sync with the window size
            if (const auto* resized = event->getIf<gl::Event::Resized>()) {
                camera.SetSize(gl::Vector2f(resized->Size));
            }
        }

        window.Clear(gl::Color(0.08f, 0.09f, 0.12f));

        shader.Use();
        shader.SetUniform("u_Camera", camera);
        triangle.Draw();

        window.Display();
    }
}
```

## How it fits together

**Layout and locations.** `PushLayout<float>(2)` is the first attribute, so it feeds `layout(location = 0)` (the position). `PushLayout<float>(3)` is the second, `layout(location = 1)` (the color). Each `Append` row must supply exactly those 2 + 3 floats per vertex, in that order. See [VertexArray](vertex-array.md).

**Pixel coordinates.** `Camera2D(position, size)` maps a `size`-pixel area of the world to the window. With position `(0, 0)` and size equal to the window, vertex coordinates are window pixels: `(0, 0)` top-left, y downwards.

**Camera uniform.** `shader.SetUniform("u_Camera", camera)` uploads the camera's view-projection matrix, which the vertex shader multiplies with each position. See [Cameras](cameras.md).

**Resizing.** The window sets the OpenGL viewport for you. The `Resized` handler keeps the camera's visible area equal to the window so pixels stay square.

> [!TIP]
> A `Camera2D` is required here to work in pixel space. If you prefer working in NDC space instead (i.e. [-1, 1]), you can skip the camera entirely.

## Make it yours

- Change the shape: change the `Append` data, or set the primitive type with `gl::PrimitiveType::TriangleStrip` / `Lines` / `Points`.
- Add a texture: [Textures](textures.md) has a textured-quad recipe in [Recipes](recipes.md).
- Draw many shapes: keep one `VertexArray` per mesh, or `Clear()` and re-`Append` one every frame.
