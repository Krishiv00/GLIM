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
