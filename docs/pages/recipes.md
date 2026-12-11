# Recipes

Longer examples that combine several GLIM classes.

## Hot-reloading a shader

```cpp
if (key->Scancode == gl::Keyboard::Scancode::F5) {
    if (shader.LoadFromFile("shaders/scene.vert", "shaders/scene.frag")) {
        std::puts("shader reloaded");
    }
}
```

A failed reload prints the compiler log and keeps the previous program.

## Post-processing with a depth-tested scene

Render the 3D scene into a `RenderTarget` created with a depth buffer, then draw a full-screen triangle that samples it.

```cpp
gl::RenderTarget target;
(void)target.Create(1280, 720, gl::RenderTarget::Format::RGBA8, false, true);

gl::VertexArray fullscreen(gl::PrimitiveType::Triangles);

gl::Shader post(
    R"(
        #version 460 core

        out vec2 v_UV;

        void main() {
            vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);

            v_UV = p;
            gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
        }
    )",

    R"(
        #version 460 core

        in vec2 v_UV;

        uniform sampler2D u_Scene;

        out vec4 FragColor;

        void main() {
            vec3 c = texture(u_Scene, v_UV).rgb;

            FragColor = vec4(vec3(dot(c, vec3(0.299, 0.587, 0.114))), 1.0);
        }
    )"
);

// each frame
target.Bind();
target.Clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
// ... draw the scene ...
gl::RenderTarget::Unbind();

window.Clear();
target.BindTexture(0);
post.SetUniform<int>("u_Scene", 0);
fullscreen.DrawEmpty(3);
window.Display();
```

## Loading dropped files

```cpp
if (const auto* drop = event->getIf<gl::Event::Dropped>()) {
    for (const std::filesystem::path& file : drop->Files) {
        if (!texture.LoadFromFile(file)) {
            // not an image
        }
    }
}
```

## GPU particles

100,000 particles moved by a compute shader and drawn as points from the same buffer.

```cpp
#include <random>
#include <vector>

#include "GLIM/Graphics.hpp"

struct Particle {
    gl::Vector2f position;
    gl::Vector2f velocity;
}; // 16 bytes, matches the GLSL struct below

int main() {
    gl::Window window(1280, 720, "Particles", gl::Mode::Mode2D);

    std::vector<Particle> particles(100000);

    std::mt19937 rng(1);
    std::uniform_real_distribution<float> px(0.f, 1280.f), py(0.f, 720.f), speed(-80.f, 80.f);

    for (Particle& p : particles) {
        p.position = gl::Vector2f(px(rng), py(rng));
        p.velocity = gl::Vector2f(speed(rng), speed(rng));
    }

    gl::SSBO buffer(0);
    buffer.Upload(particles);

    // describes how a vertex in that buffer looks: vec2 position, vec2 velocity
    gl::VertexArray layout(gl::PrimitiveType::Points);
    layout.PushLayout<float>(2);
    layout.PushLayout<float>(2);

    gl::ComputeShader compute(R"(
        #version 460 core
        layout(local_size_x = 64) in;

        struct Particle { vec2 position; vec2 velocity; };
        layout(std430, binding = 0) buffer Particles { Particle particles[]; };

        uniform float u_DeltaTime;
        uniform uint  u_Count;
        uniform vec2  u_Bounds;

        void main() {
            uint i = gl_GlobalInvocationID.x;
            if (i >= u_Count) return;

            Particle p = particles[i];
            p.position += p.velocity * u_DeltaTime;

            if (p.position.x < 0.0 || p.position.x > u_Bounds.x) p.velocity.x = -p.velocity.x;
            if (p.position.y < 0.0 || p.position.y > u_Bounds.y) p.velocity.y = -p.velocity.y;
            p.position = clamp(p.position, vec2(0.0), u_Bounds);

            particles[i] = p;
        }
    )");

    gl::Shader shader(
        R"(
            #version 460 core

            layout(location = 0) in vec2 a_Position;
            layout(location = 1) in vec2 a_Velocity;

            uniform mat4 u_Camera;

            out float v_Speed;

            void main() {
                v_Speed = clamp(length(a_Velocity) / 100.0, 0.0, 1.0);
                gl_PointSize = 2.0;
                gl_Position = u_Camera * vec4(a_Position, 0.0, 1.0);
            }
        )",

        R"(
            #version 460 core

            in float v_Speed;

            out vec4 FragColor;

            void main() {
                FragColor = vec4(mix(vec3(0.3, 0.5, 1.0), vec3(1.0, 0.6, 0.3), v_Speed), 1.0);
            }
        )"
    );

    gl::Camera2D camera(gl::Vector2f(0.f, 0.f), gl::Vector2f(window.GetSize()));

    const unsigned int count = static_cast<unsigned int>(particles.size());

    gl::Clock clock;

    while (window.IsOpen()) {
        const float dt = clock.Restart();

        while (const std::optional<gl::Event> event = window.PollEvents()) {}

        // simulate on the GPU
        compute.SetUniform<float>("u_DeltaTime", dt);
        compute.SetUniform<unsigned int>("u_Count", count);
        compute.SetUniform<gl::Vector2f>("u_Bounds", gl::Vector2f(window.GetSize()));
        compute.DispatchThreads(count);

        gl::Barrier(gl::BarrierType::Storage | gl::BarrierType::VertexAttributes);

        // draw straight from the buffer
        window.Clear(gl::Color(0.03f, 0.04f, 0.08f));

        shader.SetUniform("u_Camera", camera);
        layout.Draw(buffer);

        window.Display();
    }
}
```

The `SSBO` is bound at point `0`, which the compute shader reads and writes. The `VertexArray` is only a layout description: `layout.Draw(buffer)` reads vertices from the SSBO instead of its own CPU data. The barrier makes the compute writes visible to vertex fetching.
