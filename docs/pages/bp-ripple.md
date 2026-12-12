# Boilerplate: ripple field

A field of 3600 cubes (60 x 60) moving in a wave, drawn with **one instanced draw call**. Click to send a shockwave through it.

| Input | Action |
|---|---|
| Left click | Send a shockwave |
| Right drag | Orbit |
| Scroll | Zoom |

**Source:** `examples/ripple.cpp`, a single file. The shaders are embedded as strings.

```cpp
// GLIM - ripple field
// 3600 interactive cubes.
//
//   Left click   send a shockwave
//   Right drag   orbit
//   Scroll       zoom

#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "GLIM - Ripple Field", gl::Mode::Mode3D, gl::Style::Close);

    gl::Shader shader(
        // vertex shader code
        R"(
            #version 460 core
            layout(location = 0) in vec3 a_Position; // cube corner
            layout(location = 1) in vec2 a_Cell; // per-instance data

            uniform mat4 u_Camera;
            uniform vec2 u_Drop;
            uniform float u_Time, u_DropAge;

            out vec3 v_World;
            out vec3 v_Color;

            void main() {
                float wave = sin(length(a_Cell) * 0.35 - u_Time * 2.0);
                float ring = distance(a_Cell, u_Drop) - u_DropAge * 18.0;
                float shock = exp(-ring * ring * 0.15) * exp(-u_DropAge * 0.8);
                float height = 2.0 + 1.5 * wave + 7.0 * shock;

                v_World = a_Position * vec3(0.85, height, 0.85) + vec3(a_Cell.x, 0.0, a_Cell.y);
                v_Color = mix(vec3(0.08, 0.1, 0.45), vec3(0.1, 0.85, 0.9), wave * 0.5 + 0.5) + vec3(1.0, 0.3, 0.6) * shock * 1.5;
                v_Color *= 0.35 + 0.65 * a_Position.y;   // darker towards the floor
                gl_Position = u_Camera * vec4(v_World, 1.0);
            }
        )",

        // fragment shader code
        R"(
            #version 460 core

            in vec3 v_World;
            in vec3 v_Color;
            out vec4 FragColor;

            void main() {
                vec3 normal = normalize(cross(dFdx(v_World), dFdy(v_World)));
                float light = 0.45 + 0.55 * max(dot(normal, normalize(vec3(0.4, 1.0, 0.25))), 0.0);
                FragColor = vec4(v_Color * light, 1.0);
            }
        )"
    );

    gl::VertexArray cubes(gl::PrimitiveType::Triangles);
    cubes.PushLayout<float>(3); // a_Position

    for (int i = 0; i < 8; ++i) {
        cubes.Append((i & 1) - 0.5f, static_cast<float>((i >> 1) & 1), ((i >> 2) & 1) - 0.5f);
    }

    cubes.AppendIndices(
        4, 5, 7, 4, 7, 6, 1, 0, 2, 1, 2, 3, 5, 1, 3, 5, 3, 7,
        0, 4, 6, 0, 6, 2, 6, 7, 3, 6, 3, 2, 0, 1, 5, 0, 5, 4
    );

    cubes.PushInstanceLayout<float>(2); // a_Cell

    for (int i = 0; i < 3600; ++i) {
        cubes.AppendInstance(i % 60 - 29.5f, i / 60 - 29.5f);
    }

    gl::Camera3D camera;
    camera.SetFov(45.f);
    camera.SetAspect(static_cast<float>(window.GetSize().x) / window.GetSize().y);

    glm::vec2 drop(0.f);
    float dropTime = 0.f;
    float yaw = 0.f;
    float pitch = 0.6f;
    float distance = 67.f;

    gl::Clock clock;

    while (window.IsOpen()) {
        const float time = clock.GetElapsedTime();

        while (const auto event = window.PollEvents()) {
            if (const auto* moved = event->getIf<gl::Event::MouseMoved>();
                moved && gl::Mouse::IsButtonPressed(gl::Mouse::Button::Right)) {
                yaw += moved->Delta.x * 0.005f;
                pitch = glm::clamp(pitch + moved->Delta.y * 0.005f, 0.05f, 1.5f);
            }

            else if (const auto* wheel = event->getIf<gl::Event::MouseWheelScrolled>()) {
                distance = glm::clamp(distance * std::pow(0.9f, wheel->Delta), 8.f, 150.f);
            }

            else if (
                const auto* click = event->getIf<gl::Event::MouseButtonPressed>();
                click && click->Button == gl::Mouse::Button::Left
            ) {
                // raycast to find hit
                const gl::Vector2u size = window.GetSize();
                const glm::vec2 ndc(2.f * click->Position.x / size.x - 1.f, 1.f - 2.f * click->Position.y / size.y);
                const glm::mat4 inverse = glm::inverse(camera.GetVP());
                const glm::vec4 a = inverse * glm::vec4(ndc, -1.f, 1.f), b = inverse * glm::vec4(ndc, 1.f, 1.f);
                const glm::vec3 from = glm::vec3(a) / a.w, ray = glm::vec3(b) / b.w - from;

                if (ray.y < 0.f) {
                    const glm::vec3 hit = from - ray * (from.y / ray.y);
                    drop = {hit.x, hit.z};
                    dropTime = time;
                }
            }
        }

        const float angle = yaw + time * 0.15f;
        camera.SetPosition({distance * glm::cos(pitch) * glm::cos(angle), distance * glm::sin(pitch), distance * glm::cos(pitch) * glm::sin(angle)});
        camera.LookAt({0.f, 0.f, 0.f});

        window.Clear(gl::Color(0.02f, 0.02f, 0.06f));

        shader.SetUniform("u_Camera", camera);
        shader.SetUniform<glm::vec2>("u_Drop", drop);
        shader.SetUniform<float>("u_Time", time);
        shader.SetUniform<float>("u_DropAge", time - dropTime);

        cubes.DrawInstanced();

        window.Display();
    }
}
```

## How it fits together

**One mesh, many instances.** The cube is 8 corners and 36 indices. `PushInstanceLayout<float>(2)` adds one `a_Cell` position per cube, and `DrawInstanced()` draws all of them. See [VertexArray: instancing](vertex-array.md#instancing).

**Animation on the GPU.** The vertex data never changes. The vertex shader works out each cube's height and color from `u_Time`, `u_Drop` and `u_DropAge`, so the CPU only sends uniforms each frame.

**Lighting without normals.** The fragment shader gets each face's normal from the screen-space derivatives of the world position (`dFdx`, `dFdy`), so 8 shared corners are enough.

**Clicking.** The click position is converted to normalized device coordinates and unprojected with the inverse of `camera.GetVP()`. That gives a ray, and the point where it crosses the floor (`y = 0`) becomes the new drop.

**Camera.** `SetPosition` places the camera on a sphere around the centre from `yaw`, `pitch` and `distance`, and `LookAt` points it at the middle. It also turns slowly on its own.

The window uses `Style::Close` (fixed size), so the aspect ratio is set once and there is no `Resized` handler.

## Make it yours

- Change the grid size: update the `3600`, the `60`s and the `29.5f` offset together.
- Change the wave or the shockwave: edit `wave`, `ring` and `shock` in the vertex shader.
- Change the colors: edit the two `vec3` values passed to `mix`.
