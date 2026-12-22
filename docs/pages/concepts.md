# Core concepts

Conventions shared by every class: naming and units, coordinates, ownership, error handling, frame lifecycle.

## Naming and units

| Topic | Convention |
|---|---|
| Namespace | `gl` for everything. Widgets live in `gl::Widgets`. |
| Methods | `PascalCase` (`SetVsync`, `PollEvents`, `IsOpen`, `Event::GetIf`) |
| Angles | Always [`gl::Angle`](math.md#angles), never a raw `float` |
| Time | Seconds as `float` (`Clock`, `Profiler`) |
| Colors | `float` channels `0.0` to `1.0` (`gl::Color`) |
| Window sizes | Pixels, as `Vector2u` |

## Coordinate systems

| Space | Convention |
|---|---|
| 2D (`Camera2D`) | Origin at the **top-left** of the view, **y grows downwards** (like SFML) |
| 3D (`Camera3D`) | Right-handed, **+Y up**. Yaw `0°` looks along **+X**, yaw `-90°` along **-Z**. Counter-clockwise triangles are front faces. |
| Texture coordinates | `(0, 0)` is the **bottom-left** of an image. `Texture::LoadFromFile` flips images on load to make this true. |

## Ownership and lifetime

GLIM objects own their GPU resources and release them in the destructor.

| Type | Copy | Move |
|---|---|---|
| `Window` | no | yes |
| `VertexArray` | no | yes |
| `Shader`, `ComputeShader` | no | yes |
| `Texture`, `GpuTexture`, `CubemapTexture`, `TextureArray` | no | yes |
| `RenderTarget`, `SSBO` | no | yes |
| `TextRenderer` | no | yes |
| `Font` (CPU data only) | yes | yes |
| `Sound` | no | yes |
| `Music`, `AudioDevice` | no | no |

`Music` owns a streaming thread and `AudioDevice` is a singleton that sources register with, so both stay in place. Construct them where they will live (a local in `main`, a class member, or behind a `std::unique_ptr`).

**Order matters.** The OpenGL context belongs to the `Window`. Destroying the window destroys the context, and any `Shader`, `VertexArray` or `Texture` still alive would then call OpenGL without one. Create the `Window` first (declare it first in `main`) so it is destroyed last. `AudioDevice` follows the same rule for `Sound` and `Music`.

## Error handling

**Convention:** functions that load or create something from outside the program (`LoadFromFile`, `LoadFromSource`, `RenderTarget::Create`) return `bool`, mark it `[[nodiscard]]`, and print the reason to `std::cerr`. They don't throw. Constructors that wrap them (`Shader(src)`, `Sound(path)`, `Music(path)`) ignore the result.

| Situation | What happens |
|---|---|
| Shader file can't be opened | `false`, `[SHADER ERROR]` on `std::cerr` |
| Shader fails to compile or link | `false`, log on `std::cerr`. A shader that was already loaded stays as it was. |
| `Texture` / `CubemapTexture::LoadFromFile` fails | `false`, `[TEXTURE ERROR]` on `std::cerr` |
| `Font::LoadFromFile` / `LoadFromMemory` fails | `false`, `[FONT ERROR]` on `std::cerr` |
| `Image::LoadFromFile` fails | `false`, `[IMAGE ERROR]` on `std::cerr` |
| `Sound` / `Music::LoadFromFile` fails (missing file, unsupported format) | `false`, `[AUDIO ERROR]` on `std::cerr` |
| `RenderTarget::Create` fails | `false` |
| Window can't be created, GLFW or GLEW fail to initialise | `std::runtime_error` |
| No `AudioDevice` exists, or a second one is created | `std::runtime_error` |
| Misuse: normalizing a zero vector, using an unloaded texture or shader, appending vertices before a layout exists, using a window that wasn't created | `assert` (debug builds only) |

Windows and the audio device throw because they are constructors with nothing usable to fall back to.

## Frame lifecycle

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
| Resizable window | yes, unless `gl::Style::Close` |
| Blending | on, `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` |
| `GL_PROGRAM_POINT_SIZE` | on (set `gl_PointSize` in the vertex shader) |
| Viewport | set to the framebuffer size on every resize |
| Close button | closes the window, see [`CaptureCloseEvent`](window.md#closing) |
| `Mode3D` | depth test on, back-face culling on, front face counter-clockwise |
| `Mode2D` | depth test off, face culling off |
| `Texture` defaults | repeat on, smoothing off (nearest), mipmaps generated |
| `VertexArray` buffers | `GL_DYNAMIC_DRAW`, see [`SetUsage`](vertex-array.md#buffer-usage) |

## Shaders and the current program

`Shader::Use()` binds the program and skips the OpenGL call if it is already bound. `SetUniform` calls `Use()` itself, so a uniform always reaches the right program. See [Shaders](shader.md).

## Raw handles

Every GPU object has `GetId()` and `Window` converts to `GLFWwindow*`. GLIM wraps the common cases and leaves the rest to OpenGL. See [Using raw OpenGL](raw-opengl.md).
