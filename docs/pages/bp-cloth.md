# Boilerplate: cloth simulation

A checkered cloth of 2745 points, hung from its two top corners and simulated **entirely on the GPU** with a compute shader. Push and pull it with the mouse.

| Input | Action |
|---|---|
| Left click (hold) | Push the cloth away |
| Right click (hold) | Pull the cloth towards you |

**Source:** `examples/cloth.cpp`, a single file. The shaders are embedded as strings.

```cpp
// GLIM - cloth simulation on the GPU
//
// Left / right mouse: push away / pull closer.

#include <numbers>
#include <vector>

#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "GLIM - Cloth", gl::Mode::Mode3D, gl::Style::Close);
    glDisable(GL_CULL_FACE);

    gl::ComputeShader compute(R"(
        #version 460 core
        layout(local_size_x = 64) in;

        layout(std430, binding = 0) readonly buffer Input { vec4 current[]; };
        layout(std430, binding = 1) writeonly buffer Output { vec4 result[]; };
        layout(std430, binding = 2) buffer Previous { vec4 previous[]; };

        uniform ivec2 u_Cells;
        uniform float u_Spacing;
        uniform float u_DeltaTime;
        uniform bool u_Move;
        uniform mat4 u_Camera;
        uniform vec2 u_Mouse;
        uniform float u_Aspect;
        uniform float u_Push;

        vec3 correction = vec3(0.0);
        float totalStiffness = 0.0;

        int Index(ivec2 p) {
            return p.y * (u_Cells.x + 1) + p.x;
        }

        vec3 Move(int i, vec3 position) {
            vec4 clip = u_Camera * vec4(position, 1.0);
            float mouseDistance = length((clip.xy / clip.w - u_Mouse) * vec2(u_Aspect, 1.0));
            float push = u_Push * (1.0 - smoothstep(0.0, 0.24, mouseDistance));
            vec3 velocity = (position - previous[i].xyz) * 0.99;
            previous[i] = vec4(position, 1.0);
            return position + velocity + vec3(0.0, -6.0, push) * u_DeltaTime * u_DeltaTime;
        }

        void Link(ivec2 point, vec3 position, ivec2 offset, float stiffness) {
            for (int side = -1; side <= 1; side += 2) {
                ivec2 other = point + offset * side;
                if (any(lessThan(other, ivec2(0))) || any(greaterThan(other, u_Cells))) continue;
                vec3 delta = current[Index(other)].xyz - position;
                float distanceNow = max(length(delta), 0.0001);
                float distanceAtRest = length(vec2(offset)) * u_Spacing;
                correction += delta * (1.0 - distanceAtRest / distanceNow) * stiffness;
                totalStiffness += stiffness;
            }
        }

        vec3 LimitStretch(ivec2 point, vec3 position, ivec2 corner) {
            vec3 anchor = current[Index(corner)].xyz;
            float limit = length(vec2(point - corner)) * u_Spacing * 1.02;
            float distanceNow = length(position - anchor);
            if (distanceNow > limit) return anchor + (position - anchor) * (limit / distanceNow);
            return position;
        }

        void main() {
            int i = int(gl_GlobalInvocationID.x);
            int width = u_Cells.x + 1;
            if (i >= width * (u_Cells.y + 1)) return;
            ivec2 point = ivec2(i % width, i / width);
            vec3 position = current[i].xyz;
            bool pinned = point.y == 0 && (point.x == 0 || point.x == u_Cells.x);
            if (!pinned && u_Move) {
                position = Move(i, position);
            } else if (!pinned) {
                Link(point, position, ivec2(1, 0), 1.0);
                Link(point, position, ivec2(0, 1), 1.0);
                Link(point, position, ivec2(1, 1), 0.5);
                Link(point, position, ivec2(-1, 1), 0.5);
                Link(point, position, ivec2(2, 0), 0.2);
                Link(point, position, ivec2(0, 2), 0.2);
                position += correction / totalStiffness;
                position = LimitStretch(point, position, ivec2(0, 0));
                position = LimitStretch(point, position, ivec2(u_Cells.x, 0));
            }
            result[i] = vec4(position, 1.0);
        }
    )");

    gl::Shader shader(
        // vertex shader source
        R"(
            #version 460 core

            layout(std430, binding = 0) readonly buffer Points { vec4 points[]; };

            uniform ivec2 u_Cells;
            uniform mat4 u_Camera;

            out vec3 v_Normal;
            out vec3 v_Color;

            const int CheckSize = 4;
            const ivec2 Corners[6] = ivec2[](ivec2(0, 0), ivec2(0, 1), ivec2(1, 1), ivec2(0, 0), ivec2(1, 1), ivec2(1, 0));

            vec3 PointAt(ivec2 p) {
                p = clamp(p, ivec2(0), u_Cells);
                return points[p.y * (u_Cells.x + 1) + p.x].xyz;
            }

            void main() {
                int cellIndex = gl_VertexID / 6;
                ivec2 cell = ivec2(cellIndex % u_Cells.x, cellIndex / u_Cells.x);
                ivec2 point = cell + Corners[gl_VertexID % 6];
                vec3 across = PointAt(point + ivec2(1, 0)) - PointAt(point - ivec2(1, 0));
                vec3 down = PointAt(point + ivec2(0, 1)) - PointAt(point - ivec2(0, 1));
                bool red = (cell.x / CheckSize + cell.y / CheckSize) % 2 == 0;
                v_Normal = cross(across, down);
                v_Color = red ? vec3(0.80, 0.20, 0.22) : vec3(0.92, 0.90, 0.85);
                gl_Position = u_Camera * vec4(PointAt(point), 1.0);
            }
        )",

        // fragment shader source
        R"(
            #version 460 core

            in vec3 v_Normal;
            in vec3 v_Color;

            out vec4 FragColor;

            void main() {
                float diffuse = abs(dot(normalize(v_Normal), normalize(vec3(0.4, 0.5, 0.8))));
                FragColor = vec4(v_Color * (0.25 + 0.75 * diffuse), 1.0);
            }
        )"
    );

    constexpr int Cols = 60;
    constexpr int Rows = 44;
    constexpr float Spacing = 0.05f;
    constexpr float TimeStep = 1.f / 120.f;

    compute.SetUniform<int>("u_Cells", Cols, Rows);
    compute.SetUniform<float>("u_Spacing", Spacing);
    compute.SetUniform<float>("u_DeltaTime", TimeStep);
    compute.SetUniform<float>("u_Aspect", static_cast<float>(window.GetSize().x) / static_cast<float>(window.GetSize().y));
    shader.SetUniform<int>("u_Cells", Cols, Rows);

    gl::SSBO positions[2], previous(2); {
        std::vector<glm::vec4> points;

        for (int y = 0; y <= Rows; ++y) {
            for (int x = 0; x <= Cols; ++x) {
                points.emplace_back((x - Cols * 0.5f) * Spacing, 1.2f - y * Spacing, 0.f, 1.f);
            }
        }

        positions[0].Upload(points);
        positions[1].Upload(points);
        previous.Upload(points);
    }

    gl::VertexArray mesh(gl::PrimitiveType::Triangles);

    gl::Camera3D camera(gl::Vector3f(0.f, 0.f, 4.f), gl::Vector2f(-std::numbers::pi_v<float> *0.5f, 0.f));
    camera.SetFov(50);
    camera.SetAspect(static_cast<float>(window.GetSize().x) / static_cast<float>(window.GetSize().y));

    shader.SetUniform("u_Camera", camera);
    compute.SetUniform("u_Camera", camera);

    gl::Profiler profiler(0.5f);
    gl::Clock clock;
    float accumulator = 0.f;

    while (window.IsOpen()) {
        accumulator += std::min(clock.Restart(), 0.05f);

        while (const auto event = window.PollEvents());

        if (profiler.Tick()) {
            window.SetMetadata("FPS: " + std::to_string(profiler.GetAverageFPS()));
        }

        float push = 0.f;
        if (gl::Mouse::IsButtonPressed(gl::Mouse::Button::Left)) push -= 50.f;
        if (gl::Mouse::IsButtonPressed(gl::Mouse::Button::Right)) push += 50.f;

        const gl::Vector2f mouse(gl::Mouse::GetPosition(window));
        compute.SetUniform<float>("u_Mouse", mouse.x / window.GetSize().x * 2.f - 1.f, 1.f - mouse.y / window.GetSize().y * 2.f);
        compute.SetUniform<float>("u_Push", push);

        for (; accumulator >= TimeStep; accumulator -= TimeStep) {
            for (int pass = 0; pass < 60; ++pass) {
                gl::SSBO& input = positions[pass % 2];
                gl::SSBO& output = positions[(pass + 1) % 2];

                input.SetBinding(0);
                input.Bind();
                output.SetBinding(1);
                output.Bind();

                compute.SetUniform<bool>("u_Move", pass == 0);
                compute.DispatchThreads((Cols + 1) * (Rows + 1));
                gl::Barrier(gl::BarrierType::Storage);
            }
        }

        positions[0].SetBinding(0);
        positions[0].Bind();

        window.Clear(gl::Color(0.08f, 0.09f, 0.12f));

        shader.Use();
        mesh.DrawEmpty(Cols * Rows * 6);

        window.Display();
    }
}
```

## How it fits together

**Three buffers.** Each point's position lives in an `SSBO`. `positions[0]` and `positions[1]` take turns as input (binding 0) and output (binding 1), and `previous` (binding 2) remembers where every point was one step ago.

**60 passes per step.** The first pass (`u_Move`) applies velocity, gravity and the mouse push. The other 59 pull each point back towards its neighbours. `gl::Barrier(gl::BarrierType::Storage)` after every `DispatchThreads` makes the writes visible to the next pass. The count is even, so the newest positions always end up in `positions[0]`.

**No vertex data.** `mesh.DrawEmpty` only says how many vertices to draw. The vertex shader works out which point each one is from `gl_VertexID` and reads it straight from the SSBO, so nothing is copied back to the CPU.

**Fixed timestep.** The simulation always advances in steps of 1/120 s, whatever the frame rate.

**Fixed window.** `gl::Style::Close` disables resizing, so the camera and aspect ratio are set once.

**Raw OpenGL.** `glDisable(GL_CULL_FACE)` keeps both sides of the cloth visible.

**FPS.** `gl::Profiler` reports twice a second and `window.SetMetadata` shows the value in the title bar.

## Make it yours

- Change `CheckSize` in the vertex shader for bigger or smaller squares.
- Change the `50.f` values to push harder or softer.
- Raise `Cols` and `Rows` and lower `Spacing` for a finer cloth. A finer cloth needs more passes to stay as stiff; keep the number even.
- Move the pins by editing `pinned` in the compute shader, and pass the same points to `LimitStretch`.
