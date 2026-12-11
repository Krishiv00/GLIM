# Shaders

`gl::Shader` compiles and links a vertex + fragment shader pair and gives you a typed way to set uniforms. `gl::ComputeShader` does the same for compute programs (see [SSBO and compute](ssbo-compute.md)). Both derive from `ShaderBase`, which holds everything they share: the program object, `Use()`, `SetUniform` and `GetId()`.

```cpp
#include "GLIM/Graphics.hpp"
```

## Loading

Shaders are created from GLSL **source strings**:

```cpp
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
```

To keep GLSL in files, load it with `LoadFromFile`:

```cpp
gl::Shader shader;

if (!shader.LoadFromFile("shaders/basic.vert", "shaders/basic.frag")) {
    // compile or link error, the log is on std::cerr
}
```

Paths are relative to the program's working directory. A file that can't be opened throws `std::runtime_error`.

The GLSL version must match the 4.6 core context: `#version 460 core` (or any version from `330 core` up).

### Errors and reloading

Compile and link errors are always reported, in debug and release builds. The log is printed to `std::cerr` (`[SHADER ERROR] (VERTEX): ...` or `[PROGRAM LINK ERROR]: ...`) and the load function returns `false`.

Loading again on an existing shader replaces the program and clears its uniform cache. If the new source fails, the previous program is **kept**, so a bad edit during hot-reload doesn't break a working shader.

```cpp
if (key->Scancode == gl::Keyboard::Scancode::F5) {
    (void)shader.LoadFromFile("shaders/basic.vert", "shaders/basic.frag");
}
```

The constructor ignores the result of loading, so use `LoadFromSource` / `LoadFromFile` when you need to check it.

## Using a shader

```cpp
shader.Use();                             // bind the program
shader.SetUniform("u_Camera", camera);
shader.SetUniform<float>("u_Time", time);
vertices.Draw();
```

`Use()` binds the program, and does nothing if it is already the bound one. `SetUniform` calls `Use()` itself, so a uniform always reaches the correct program, whichever shader was bound before.

> [!NOTE]
> The "already bound" check is GLIM's own bookkeeping. If you bind a program with raw `glUseProgram`, call `gl::Shader::InvalidateBinding()` afterwards so the next `Use()` binds again. See [Using raw OpenGL](raw-opengl.md).

## Setting uniforms

`SetUniform<T>(name, args...)` picks the right `glUniform*` call from `T` and the number of arguments.

| Call | GLSL uniform type |
|---|---|
| `SetUniform<float>("u", x)` | `float` |
| `SetUniform<float>("u", x, y)` | `vec2` |
| `SetUniform<float>("u", x, y, z)` | `vec3` |
| `SetUniform<float>("u", x, y, z, w)` | `vec4` |
| `SetUniform<int>("u", i)` | `int`, `sampler2D` (the texture unit) |
| `SetUniform<int>("u", x, y)` / `(x, y, z)` / `(x, y, z, w)` | `ivec2` / `ivec3` / `ivec4` |
| `SetUniform<unsigned int>("u", ...)` with 1 to 4 values | `uint`, `uvec2`, `uvec3`, `uvec4` |
| `SetUniform<bool>("u", b)` | `bool` |
| `SetUniform<gl::Vector2f>("u", v)` / `SetUniform<glm::vec2>("u", v)` | `vec2` |
| `SetUniform<gl::Vector3f>("u", v)` / `SetUniform<glm::vec3>("u", v)` | `vec3` |
| `SetUniform<glm::vec4>("u", v)` / `SetUniform<gl::Color>("u", c)` | `vec4` |
| `SetUniform<glm::mat3>("u", m)` | `mat3` |
| `SetUniform<glm::mat4>("u", m)` | `mat4` |
| `SetUniform("u", camera)` | `mat4`, the camera's view-projection matrix (`Shader` only) |

```cpp
shader.SetUniform<float>("u_Time", clock.GetElapsedTime());
shader.SetUniform<gl::Color>("u_Tint", gl::Color(1.f, 0.5f, 0.2f));
shader.SetUniform<gl::Vector3f>("u_LightPos", lightPosition);
shader.SetUniform<glm::mat4>("u_Model", model);
shader.SetUniform<int>("u_Texture", 0);     // sampler reads texture unit 0
shader.SetUniform("u_Camera", camera);
```

- Uniform locations are cached by name.
- A name that doesn't exist in the shader is **silently ignored**. The GLSL compiler removes uniforms that are not used, so a typo and an unused uniform look the same.
- Uniform arrays, `mat2` and `double` uniforms are not covered by `SetUniform`. Use OpenGL directly: `glUniform1fv(glGetUniformLocation(shader.GetId(), "u_Weights"), 8, weights);`. The shader must be bound first (`shader.Use()`).

## Member reference

| Member | Description |
|---|---|
| `Shader()` | Empty shader |
| `Shader(std::string_view vertSource, std::string_view fragSource)` | Compile from source |
| `bool LoadFromSource(vertSource, fragSource)` | (Re)load from source. `[[nodiscard]]` |
| `bool LoadFromFile(vertPath, fragPath)` | (Re)load from files. `[[nodiscard]]` |
| `void Use() const` | Bind the program, unless it is already bound |
| `void SetUniform<T>(name, args...) const` | Set a uniform. Binds the program first. |
| `void SetUniform(name, const Camera&) const` | Upload a camera's view-projection matrix |
| `static void InvalidateBinding()` | Forget which program is bound, see the note above |
| `unsigned int GetId() const` | The raw OpenGL program object |

`Shader` is move-only.

## GLSL attribute locations

`layout(location = N)` in the vertex shader matches the **N-th** `PushLayout` call on your [VertexArray](vertex-array.md).
