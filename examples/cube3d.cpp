// GLIM - 3D scene with a free-fly camera
// A spinning cube in the middle of a floor grid.
//
//   W A S D        move (relative to where you look)
//   Space / Shift  up / down
//   Ctrl           move faster
//   Mouse          look around
//   Tab            release / recapture the mouse
//   Escape         quit

#include <numbers> // for pi

#include "GLIM/Graphics.hpp"

constexpr float HalfPi = std::numbers::pi * 0.5f;

static void AddFace(gl::VertexArray& va, gl::Vector3f a, gl::Vector3f b, gl::Vector3f c, gl::Vector3f d, gl::Color color) {
    for (const gl::Vector3f& p : {a, b, c, a, c, d}) {
        va.Append(p, color.r, color.g, color.b);
    }
}

static void BuildCube(gl::VertexArray& va) {
    constexpr float h = 0.5f;

    AddFace(va, gl::Vector3f(-h, -h, h), gl::Vector3f(h, -h, h), gl::Vector3f(h, h, h), gl::Vector3f(-h, h, h), gl::Color(0.90f, 0.30f, 0.30f)); // +Z
    AddFace(va, gl::Vector3f(h, -h, -h), gl::Vector3f(-h, -h, -h), gl::Vector3f(-h, h, -h), gl::Vector3f(h, h, -h), gl::Color(0.30f, 0.50f, 0.95f)); // -Z
    AddFace(va, gl::Vector3f(h, -h, h), gl::Vector3f(h, -h, -h), gl::Vector3f(h, h, -h), gl::Vector3f(h, h, h), gl::Color(0.35f, 0.85f, 0.45f)); // +X
    AddFace(va, gl::Vector3f(-h, -h, -h), gl::Vector3f(-h, -h, h), gl::Vector3f(-h, h, h), gl::Vector3f(-h, h, -h), gl::Color(0.95f, 0.80f, 0.30f)); // -X
    AddFace(va, gl::Vector3f(-h, h, h), gl::Vector3f(h, h, h), gl::Vector3f(h, h, -h), gl::Vector3f(-h, h, -h), gl::Color(0.85f, 0.45f, 0.90f)); // +Y
    AddFace(va, gl::Vector3f(-h, -h, -h), gl::Vector3f(h, -h, -h), gl::Vector3f(h, -h, h), gl::Vector3f(-h, -h, h), gl::Color(0.30f, 0.85f, 0.85f)); // -Y
}

static void BuildGrid(gl::VertexArray& grid, int halfSize) {
    const float e = static_cast<float>(halfSize);

    for (int i = -halfSize; i <= halfSize; ++i) {
        const float f = static_cast<float>(i);

        // gizmo
        const gl::Color lineAlongX = i == 0 ? gl::Color(0.85f, 0.25f, 0.25f) : gl::Color(0.28f, 0.30f, 0.36f);
        const gl::Color lineAlongZ = i == 0 ? gl::Color(0.25f, 0.45f, 0.90f) : gl::Color(0.28f, 0.30f, 0.36f);

        grid.Append(gl::Vector3f(-e, 0.f, f), lineAlongX.r, lineAlongX.g, lineAlongX.b);
        grid.Append(gl::Vector3f(e, 0.f, f), lineAlongX.r, lineAlongX.g, lineAlongX.b);

        grid.Append(gl::Vector3f(f, 0.f, -e), lineAlongZ.r, lineAlongZ.g, lineAlongZ.b);
        grid.Append(gl::Vector3f(f, 0.f, e), lineAlongZ.r, lineAlongZ.g, lineAlongZ.b);
    }
}

int main() {
    // Mode3D turns on the depth test and back-face culling
    gl::Window window(1280, 720, "GLIM - 3D Scene", gl::Mode::Mode3D);

    // locks fps to monitor
    window.SetVsync(true);

    gl::Shader shader(
        // vertex shader code
        R"(
            #version 460 core

            layout(location = 0) in vec3 a_Position;
            layout(location = 1) in vec3 a_Color;

            uniform mat4 u_Camera; // projection * view, uploaded with shader.SetUniform("u_Camera", camera)
            uniform mat4 u_Model;  // per-object transform

            out vec3 v_Color;

            void main() {
                v_Color = a_Color;
                gl_Position = u_Camera * u_Model * vec4(a_Position, 1.0);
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

    gl::VertexArray cube(gl::PrimitiveType::Triangles);
    cube.PushLayout<float>(3); // position: vec3
    cube.PushLayout<float>(3); // color: vec3
    BuildCube(cube);

    gl::VertexArray grid(gl::PrimitiveType::Lines);
    grid.PushLayout<float>(3); // position: vec3
    grid.PushLayout<float>(3); // color: vec3
    BuildGrid(grid, 10);

    gl::Camera3D camera(gl::Vector3f(0.f, 1.6f, 4.f), gl::Vector2f(-HalfPi, -0.25f));
    camera.SetFov(70);
    camera.SetAspect(
        static_cast<float>(window.GetSize().x) /
        static_cast<float>(window.GetSize().y)
    );

    bool captured = true;

    // center mouse on window
    gl::Mouse::SetPosition(window, gl::Vector2i(window.GetSize() / 2u));

    constexpr float lookSensitivity = 0.00175f; // radians per pixel
    constexpr float walkSpeed = 4.f; // units per second
    constexpr float sprintSpeed = 12.f;

    gl::Clock frameClock;
    gl::Clock totalClock;

    while (window.IsOpen()) {
        const float dt = frameClock.Restart();

        while (const std::optional<gl::Event> event = window.PollEvents()) {
            if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
                if (key->Scancode == gl::Keyboard::Scancode::Escape) {
                    window.Close();
                }

                if (key->Scancode == gl::Keyboard::Scancode::Tab) {
                    captured = !captured;
                    window.SetMouseVisible(!captured);
                    if (captured) gl::Mouse::SetPosition(window, gl::Vector2i(window.GetSize() / 2u));
                }
            }

            if (const auto* resized = event->getIf<gl::Event::Resized>()) {
                // a minimized window reports a height of 0
                if (resized->Size.y > 0u) {
                    camera.SetAspect(
                        static_cast<float>(resized->Size.x) /
                        static_cast<float>(resized->Size.y)
                    );
                }
            }

            if (const auto* moved = event->getIf<gl::Event::MouseMoved>()) {
                if (captured) {
                    // mouse right -> turn right, mouse down -> look down
                    camera.Rotate(gl::Vector2f(
                        static_cast<float>(moved->Delta.x) * lookSensitivity,
                        static_cast<float>(-moved->Delta.y) * lookSensitivity
                    ));
                }
            }

            if (event->is<gl::Event::FocusLost>()) {
                captured = false;
                window.SetMouseVisible(true);
            }
        }

        if (captured) {
            // snap mouse to widow center every frame if captured
            gl::Mouse::SetPosition(window, gl::Vector2i(window.GetSize() / 2u));
        }

        // keyboard movement
        gl::Vector3f move;

        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::W)) move += camera.GetForward();
        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::S)) move -= camera.GetForward();
        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::D)) move += camera.GetRight();
        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::A)) move -= camera.GetRight();
        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::Space)) move += gl::Vector3f(0.f, 1.f, 0.f);
        if (gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::LShift)) move -= gl::Vector3f(0.f, 1.f, 0.f);

        if (move.LengthSquared() > 0.f) {
            const float speed = gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::LControl) ? sprintSpeed : walkSpeed;
            camera.Move(move.Normalize() * (speed * dt));
        }

        // draw
        window.Clear(gl::Color(0.06f, 0.08f, 0.13f));

        shader.Use();
        shader.SetUniform("u_Camera", camera);

        // the floor stays where it is
        shader.SetUniform<glm::mat4>("u_Model", glm::mat4(1.f));
        grid.Draw();

        // the cube sits on the floor in the middle and spins
        const float t = totalClock.GetElapsedTime();

        glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.6f, 0.f));
        model = glm::rotate(model, t * 0.8f, glm::normalize(glm::vec3(0.3f, 1.f, 0.2f)));

        shader.SetUniform<glm::mat4>("u_Model", model);
        cube.Draw();

        window.Display();
    }
}
