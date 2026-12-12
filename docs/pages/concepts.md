# Core concepts

The conventions that apply to every class in GLIM: naming and units, coordinate systems, ownership and lifetime, error handling and the frame lifecycle.

## Naming and units

| Topic | Convention |
|---|---|
| Namespace | `gl` for everything. The widgets live in `gl::Widgets`. |
| Methods | `PascalCase` (`SetVsync`, `PollEvents`, `IsOpen`) |
| Angles | **Radians** everywhere, except `Camera3D::SetFov`, which takes **degrees**. |
| Time | Seconds as `float` (`Clock`, `Profiler`). |
| Colors | `float` channels from `0.0` to `1.0` (`gl::Color`). |
| Window sizes | Pixels, as `Vector2u`. |

## Coordinate systems

| Space | Convention |
|---|---|
| 2D (`Camera2D`) | The origin is the **top-left** of the view and **y grows downwards**, like SFML. |
| 3D (`Camera3D`) | Right-handed, **+Y is up**. Yaw `0` looks along **+X**, yaw `-pi/2` looks along **-Z**. Counter-clockwise triangles are front faces. |
| Texture coordinates | `(0, 0)` is the **bottom-left** of an image. `Texture::LoadFromFile` flips images on load so this holds. |

## Ownership and lifetime

GLIM objects own their GPU resources and release them in the destructor. Nothing has to be deleted by hand.

| Type | Copy | Move |
|---|---|---|
| `Window` | no | yes |
| `VertexArray` | no | yes |
| `Shader`, `ComputeShader` | no | yes |
| `Texture`, `GpuTexture`, `CubemapTexture` | no | yes |
| `RenderTarget`, `SSBO` | no | yes |
| `Sound` | no | yes |
| `Music`, `AudioDevice` | no | no |

`Music` owns a streaming thread and `AudioDevice` is a singleton that sources register themselves with, so both stay in place. Construct them where they will live (a local in `main`, a member of a class, or behind a `std::unique_ptr`).

**Order matters.** The OpenGL context belongs to the `Window`. Destroying the window destroys the context, after which any remaining `Shader`, `VertexArray` or `Texture` would call OpenGL with no context. Create the `Window` first and let it be destroyed last. In `main`, declare it first.

`AudioDevice` follows the same rule for `Sound` and `Music`.

## Error handling

| Situation | What happens |
|---|---|
| Window cannot be created | `std::runtime_error` |
| A shader file cannot be opened | `std::runtime_error` |
| Shader fails to compile or link | The log is printed to `std::cerr` and `LoadFromSource` / `LoadFromFile` returns `false`. A shader that was already loaded stays as it was. |
| `Texture` / `CubemapTexture::LoadFromFile` fails | Returns `false` |
| `RenderTarget::Create` fails | Returns `false` |
| `Sound` / `Music` file missing or unsupported | `std::runtime_error` |
| No `AudioDevice` exists, or a second one is created | `std::runtime_error` |
| Misuse: normalizing a zero vector, using an unloaded texture or shader, appending vertices before a layout exists | `assert` (debug builds only) |

## The frame lifecycle

```text
while (window.IsOpen()) {
    PollEvents loop          // delivers events, updates Keyboard / Mouse state
    update
    window.Clear(...)
    shader.Use(); set uniforms; draw
    window.Display()         // swap buffers, apply framerate limit
}
```

## State GLIM sets up

| State | Value |
|---|---|
| Context | OpenGL 4.6, core profile |
| Vsync | off (`SetVsync` turns it on) |
| Resizable window | yes, unless you pass `gl::Style::Close` |
| Blending | on, `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` |
| `GL_PROGRAM_POINT_SIZE` | on (set `gl_PointSize` in your vertex shader) |
| Viewport | set to the framebuffer size on every resize |
| `Mode3D` | depth test on, back-face culling on, front face counter-clockwise, cursor hidden |
| `Mode2D` | depth test off, face culling off |
| `Texture` defaults | repeat on, smoothing off (nearest), mipmaps generated |

## Shaders and the current program

`Shader::Use()` binds the program and skips the OpenGL call when that shader is already bound. `SetUniform` calls `Use()` itself, so setting a uniform always reaches the right program. See [Shaders](shader.md).

## Raw handles

Every GPU object has `GetId()` and `Window` converts to `GLFWwindow*`. GLIM wraps the common cases and leaves everything else to OpenGL itself. See [Using raw OpenGL](raw-opengl.md).
