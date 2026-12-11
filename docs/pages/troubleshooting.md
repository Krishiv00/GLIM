# Troubleshooting

Find your symptom, read the likely cause.

## The window doesn't open / throws "failed to create window"

GLIM requests an **OpenGL 4.6 core** context. This fails if your GPU or driver doesn't support 4.6 (old hardware, remote desktop, some virtual machines, macOS). Update your graphics driver first. On laptops with two GPUs, make sure the program runs on the dedicated one.

## Black screen

Work through this list:

1. **Did the shader compile?** Compile and link errors are printed to `std::cerr`. Read the console. See [Shaders](shader.md#errors-and-reloading).
2. **Is the shader bound?** Call `shader.Use()` before `Draw()`.
3. **Does the vertex data match the layout?** Each vertex must supply exactly the floats your `PushLayout` calls describe, using `float` literals (`1.f`, not `1`). See [VertexArray](vertex-array.md#2-append-vertices).
4. **Is the geometry inside the view?** In 2D, positions are in pixels relative to the `Camera2D`. A triangle with coordinates in `-0.5..0.5` is a half-pixel dot. In 3D, check the camera position and direction.
5. **Is the uniform name right?** Misspelled or unused uniforms are silently ignored, so `u_Camera` stays an identity/zero matrix.

## Something is missing in 3D (a face or whole object invisible)

`Mode3D` culls back faces. Triangles must be **counter-clockwise when seen from the front**. If a mesh is invisible from outside but visible from inside, its winding is reversed. Reorder two vertices of each triangle, or turn culling off with `glDisable(GL_CULL_FACE)` while debugging.

## The 3D image is stretched

`Camera3D` starts with aspect ratio `1`. Call `camera.SetAspect(width / height)` at start and in your `Resized` handler. See [Cameras](cameras.md#defaults).

## My uniform has no effect

- The uniform may be unused in the GLSL (the compiler removes it), or the name has a typo. Both fail silently.
- A `sampler2D` needs the **texture unit number** as an `int`: `shader.SetUniform<int>("u_Texture", 0)`.
- `vec4` uniforms are set with four floats: `SetUniform<float>("u", r, g, b, a)`.

## Shader file not found

`std::runtime_error: Failed to open file: shaders/x.vert`. Paths given to `LoadFromFile` are relative to the **working directory**, not the executable. Run from the right folder or set the working directory in your IDE.

## Crash on exit, or crash in a destructor

An OpenGL object (`Shader`, `VertexArray`, `Texture`, ...) is being destroyed **after** the `Window`, so its context no longer exists. Declare the `Window` first so it is destroyed last. The same applies to `AudioDevice` and `Sound` / `Music`. See [Core concepts](concepts.md#ownership-and-lifetime).

This also happens with objects stored in globals or `static` variables, which outlive `main`.

## Mouse look drifts or does not work

- Make sure you re-centre the cursor every frame and don't apply look while the window is unfocused or the mouse is released. See [Cameras: mouse look](cameras.md#mouse-look).
- Recentering relies on moving the cursor from code. On platforms where that is restricted (some Wayland setups), use `window.SetMouseCaptured(true)` instead and keep using the `MouseMoved` deltas.
- `Mode3D` hides the cursor but doesn't lock it. If it escapes the window, input stops until it comes back. Recentering prevents this.

## Keys feel stuck or stale

`Keyboard::IsKeyPressed` is updated while events are polled. Make sure `PollEvents()` is drained **every frame** (the inner `while`), including when a menu or pause screen is shown. See [Keyboard and mouse](input.md).

If you hold a key and the window loses focus (Alt-Tab), the key-release may never arrive. Clear your own flags on `FocusLost`.

## Texture is upside down or white

- **Upside down:** GLIM flips images on load so `v = 0` is the bottom. In 2D, where y points down, your top edge needs `v = 1`. See the quad in [VertexArray](vertex-array.md#common-recipes).
- **White / black:** the sampler wasn't told its unit (`SetUniform<int>("u_Texture", 0)`), the texture isn't `Bind()`ed, or `LoadFromFile` returned `false`. Always check its return value.
- **Blurry pixel art / pixelated photos:** `SetSmooth(false)` is the default (nearest). Use `SetSmooth(true)` for smooth filtering.

## Vertex data looks like garbage

Every `Append` argument contributes its own bytes. `Append(1, 0, 0)` writes **ints**, not floats. Write `1.f, 0.f, 0.f`. Also check that the attribute counts in your `PushLayout` calls add up to what you append per vertex.

## `Normalize()` assertion / NaN positions

`Vector::Normalize()` asserts on a zero-length vector (debug) and produces NaN (release). Check `LengthSquared() > 0.f` first. This commonly happens when no movement key is held.

## Build and link errors

| Error | Cause |
|---|---|
| `undefined reference to gl::...` | `-lglim` missing, or placed **after** its dependencies on the command line |
| `multiple definition of stbi_...` or `mp3dec_...` | You defined `STB_IMAGE_IMPLEMENTATION` or `MINIMP3_IMPLEMENTATION` yourself. GLIM's sources already do. |
| `cannot find GL/glew.h`, `STB/stb_image.h` or `MMP3/minimp3_ex.h` | Include path missing. `STB` and `MMP3` are folder names. See [Installation](installation.md#dependencies). |
| `undefined reference to glewInit` (static GLEW) | Define `GLEW_STATIC` and link the static GLEW library, or link the dynamic one |
| Errors about `requires`, concepts or designated initializers | Compile with `-std=c++20` |
| `undefined reference to glfwGetWindowTitle` | GLFW older than 3.4. Update GLFW. |

## Audio problems

- `AudioDevice: no instance exists` or `only one instance allowed`: create exactly one `gl::AudioDevice`, before any `Sound` / `Music`.
- No sound but no error: check `SetVolume`, the system output device, and that the file is PCM WAV or MP3.
- `Sound: unsupported format`: compressed WAV variants (ADPCM, float) are not supported. Re-export as 16-bit PCM.

## Clipboard returns nothing on Linux

`gl::Clipboard` calls `xclip` or `xsel`. Install one of them.
