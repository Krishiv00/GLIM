# Troubleshooting

Find your symptom, read the likely cause.

## The window doesn't open / throws `std::runtime_error`

GLIM requests an **OpenGL 4.6 core** context. It fails if the GPU or driver doesn't support 4.6 (old hardware, remote desktop, some virtual machines). Update the graphics driver. On laptops with two GPUs, run the program on the dedicated one. The exception message says whether GLFW, GLEW or window creation failed.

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

`[SHADER ERROR] failed to open file: shaders/x.vert` and `LoadFromFile` returns `false`. Paths are relative to the **working directory**, not the executable. Run from the right folder or set the working directory in the IDE. Same for textures (`[TEXTURE ERROR]`) and audio (`[AUDIO ERROR]`).

## Crash on exit, or crash in a destructor

An OpenGL object (`Shader`, `VertexArray`, `Texture`, ...) is being destroyed **after** the `Window`, so its context no longer exists. Declare the `Window` first so it is destroyed last. The same applies to `AudioDevice` and `Sound` / `Music`. See [Core concepts](concepts.md#ownership-and-lifetime).

This also happens with objects stored in globals or `static` variables, which outlive `main`.

## Mouse look drifts or does not work

- Call `window.SetMouseCaptured(true)`. Hiding the cursor with `SetMouseVisible(false)` does not lock it, so it can leave the window.
- Only rotate the camera while `window.IsMouseCaptured()` is `true`.
- Don't also move the cursor with `gl::Mouse::SetPosition` while it is captured. It isn't needed. See [Cameras: mouse look](cameras.md#mouse-look).

## The window won't close

`window.CaptureCloseEvent(true)` is on, so the close button only sends `Event::Closed`. Handle it and call `window.Close()`. See [Window](window.md#closing).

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
| `make`: `CMake was not found` | Install [CMake](https://cmake.org) 3.18+ and open a new terminal so it is on `PATH`. |
| `make`: `... is a MinGW build with win32 threads` | Use a MinGW-w64 with **posix** threads (the winlibs.com and MSYS2 builds have it). `std::thread` doesn't exist in the win32-threads flavour. |
| `make`: download or hash error | The dependency downloads need internet on the first run. If the hash is rejected, the file at that URL changed: see the version and hash lines at the top of `scripts/deps.cmake`. If an antivirus or proxy blocks the download, fetch the archives in a browser and put them in `third_party/downloads/` as `glfw-3.4.zip`, `glew-2.2.0.tgz`, `glm-1.0.1.zip` and `openal-soft-1.24.3.tar.bz2`. `make` uses them when the hash matches. |
| `undefined reference to gl::...` | The library for that module is missing from your link line (`-lglim-system` for vectors, input, clipboard; `-lglim-graphics` for the window; `-lglim-audio`; `-lglim-widgets`). |
| `undefined reference to glfw...`, `glew...` or `al...` | You are not linking any GLIM library that contains them: GLFW and GLEW live in `graphics`, OpenAL in `audio`. Don't link them separately. |
| `undefined reference to glViewport`, `glEnable`, `glBlendFunc`, ... | Your code calls OpenGL directly in a dev (DLL) build. Add `-lopengl32` after the GLIM libraries. |
| `multiple definition of stbi_...` or `mp3dec_...` | You defined `STB_IMAGE_IMPLEMENTATION` or `MINIMP3_IMPLEMENTATION` yourself. GLIM's sources already do. |
| `multiple definition of glfw...`, `glew...` or `al...` | You also link your own GLFW, GLEW or OpenAL. Remove it; GLIM carries its own copy. |
| `cannot find GL/glew.h`, `GLFW/glfw3.h`, `glm/glm.hpp`, `AL/al.h`, `STB/stb_image.h` or `MMP3/minimp3_ex.h` | `-IGLIM/include` is missing, or you haven't run `make` in the GLIM folder yet (that is what creates those folders). |
| The program exits at once or says a DLL is missing (`glim-graphics.dll`, ...) | A dev (DLL) build needs `GLIM/bin` on `PATH`. Or build with the static libraries (`-static -lglim-...-s`). |
| `libstdc++-6.dll` or `libwinpthread-1.dll` missing | Your MinGW `bin` folder isn't on `PATH`. Or link statically with `-static`. |
| Errors about `requires`, concepts or designated initializers | Compile with `-std=c++20` or newer |

## Audio problems

- `AudioDevice: no instance exists` or `only one instance allowed` (`std::runtime_error`): create exactly one `gl::AudioDevice`, before any `Sound` / `Music`.
- No sound and no error: check `SetVolume`, the system output device, and that the file is PCM WAV or MP3. A `Sound(path)` / `Music(path)` constructor ignores load failures, look for `[AUDIO ERROR]` on `std::cerr`.
- `[AUDIO ERROR] ... only PCM wav files are supported`: ADPCM and float WAV aren't supported. Re-export as 16-bit PCM.
