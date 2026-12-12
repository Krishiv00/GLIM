# Window

`gl::Window` creates the OS window and the OpenGL context, runs the event queue and presents frames.

```cpp
#include "GLIM/Graphics.hpp"   // Window.hpp, Color.hpp and VideoMode.hpp come with it
```

## Creating a window

```cpp
gl::Window window(1280, 720, "My App", gl::Mode::Mode3D);
```

| Parameter | Type | Meaning |
|---|---|---|
| `width`, `height` | `unsigned int` | Size in pixels |
| `title` | `const char*` | Window title |
| `mode` | `gl::Mode` | `Mode2D` or `Mode3D`, see [Modes](#modes). Required. |
| `style` | `gl::Style` | Optional, default `Style::Default` |
| `state` | `gl::State` | Optional, default `State::Windowed` |

To create the window later (for example as a class member), default-construct it and call `Create` with the same arguments:

```cpp
gl::Window window;
window.Create(1280, 720, "My App", gl::Mode::Mode2D);
```

Creation throws `std::runtime_error("failed to create window")` if no OpenGL 4.6 core context can be made. The window is centred on the primary monitor.

`Window` can't be copied but can be moved. Destroying the last window terminates GLFW and the OpenGL context, so create the window before any other GLIM object that owns GPU resources and let it be destroyed last. See [Core concepts](concepts.md#ownership-and-lifetime).

## Modes

| `gl::Mode` | OpenGL setup |
|---|---|
| `Mode2D` | Depth test off, face culling off |
| `Mode3D` | Depth test on, back-face culling on (counter-clockwise = front) |

Both modes enable alpha blending and `GL_PROGRAM_POINT_SIZE`. The mode is applied once, at creation. Everything it sets can be changed afterwards with raw OpenGL.

Neither mode touches the mouse cursor. It stays visible until you call `SetMouseVisible(false)` or `SetMouseCaptured(true)`.

## Style and state

| Enum | Values |
|---|---|
| `gl::Style` | `Default`: resizable. `Close`: fixed size. |
| `gl::State` | `Windowed`, `Fullscreen` (primary monitor) |

```cpp
gl::Window fixed(800, 600, "Fixed size", gl::Mode::Mode2D, gl::Style::Close);
gl::Window full(1920, 1080, "Fullscreen", gl::Mode::Mode3D, gl::Style::Default, gl::State::Fullscreen);
```

## The main loop methods

| Method | Description |
|---|---|
| `bool IsOpen() const` | `false` once the window was closed (close button or `Close()`) |
| `std::optional<Event> PollEvents()` | Returns the next event, or `std::nullopt` when the queue is empty. See [Events](events.md). `[[nodiscard]]` |
| `void Clear(Color color = Color::Black, bool clearDepth = true)` | Clears the color buffer and, unless `clearDepth` is `false`, the depth buffer |
| `void Display()` | Swaps buffers, then waits to meet the framerate limit if one is set |
| `void Close()` | Closes the window. `IsOpen()` turns `false`. |

`PollEvents()` only asks the OS for new events when its internal queue is empty.

## Framerate and vsync

| Method | Description |
|---|---|
| `void SetVsync(bool vsync)` | Sync buffer swaps to the monitor refresh rate. Off by default. |
| `bool GetVsync() const` | The current setting |
| `void SetFramerateLimit(unsigned int fps)` | Cap the framerate. `0` removes the cap. |

The limiter sleeps for most of the frame and spins for the last few milliseconds, so it is accurate but keeps one CPU core busy near the end of each frame.

## Title and metadata

| Method | Description |
|---|---|
| `void SetTitle(const std::string&)` | Replaces the whole title |
| `void SetMetadata(const std::string&)` | Keeps the part of the title before the first `" | "` and appends `" | <metadata>"` |

```cpp
window.SetTitle("My App");
window.SetMetadata("FPS: 144");   // "My App | FPS: 144"
window.SetMetadata("FPS: 143");   // "My App | FPS: 143"
```

## Size, position and state

| Method | Description |
|---|---|
| `Vector2u GetSize() const` | Window size in screen coordinates |
| `Vector2u GetFramebufferSize() const` | Size of the drawable area in pixels. Equal to `GetSize()` unless the screen is scaled (HiDPI). The `Resized` event and the OpenGL viewport use this size. |
| `void SetSize(Vector2u)` | Resize the window |
| `Vector2i GetPosition() const` | Top-left corner on the desktop |
| `void SetPosition(Vector2i)` | Move the window |
| `void SetFullscreen(bool)` | Switch between fullscreen (primary monitor, desktop resolution) and windowed. The previous windowed size and position are restored. |
| `void ToggleFullscreen()` | Flip the fullscreen state |
| `bool GetFullscreen() const` | Current state |
| `void Maximize()` | Maximize the window |
| `void Minimize()` | Minimize (iconify) the window |
| `void Restore()` | Undo `Maximize` or `Minimize` |

### Aspect ratio and size limits

| Method | Description |
|---|---|
| `void SetAspect(unsigned int num, unsigned int denom)` | Lock the window to an aspect ratio while resizing. `0` in either argument removes the lock. |
| `void SetLimits(Vector2u minSize, Vector2u maxSize)` | Smallest and largest size the user can resize to. `0` in a component means no limit for that component. |

```cpp
window.SetAspect(16, 9);
window.SetLimits(gl::Vector2u(640, 360), gl::Vector2u(0, 0));   // at least 640x360, no maximum
```

## Appearance and attention

| Method | Description |
|---|---|
| `void SetOpacity(float)` | `0` is invisible, `1` is opaque. Values are clamped. |
| `void SetAlwaysOnTop(bool)` | Keep the window above all others |
| `void SetBorderless(bool)` | Remove or restore the title bar and border |
| `void RequestAttention()` | Flash or bounce the taskbar icon until the window is focused |

## Mouse cursor and key repeat

| Method | Description |
|---|---|
| `void SetMouseVisible(bool)` | Whether the cursor is shown while over the window. `true` by default. It does not lock the cursor. |
| `void SetMouseCaptured(bool)` | `true`: the cursor is hidden and locked to the window, and `MouseMoved` keeps reporting how far it moved (with raw, unfiltered motion where supported). `false`: releases it. Made for mouse look. |
| `bool IsMouseCaptured() const` | Whether the cursor is captured |
| `void SetKeyRepeatEnabled(bool)` | When `false`, holding a key sends one `KeyPressed` event instead of repeats. Polled `Keyboard` state is unaffected. |

Visibility and capture are separate settings. A captured cursor is always hidden, and releasing it restores whatever `SetMouseVisible` was last set to.

For mouse look in 3D see [Cameras](cameras.md#mouse-look).

## Desktop video mode

```cpp
gl::VideoMode desktop = gl::VideoMode::GetDesktopMode();
// desktop.Size         -> Vector2u, primary monitor resolution
// desktop.RefreshRate  -> unsigned int, in Hz
```

Call it after a `Window` exists (GLFW must be initialised). Without a monitor it returns zeros.

## Raw GLFW access

A `Window` converts implicitly to `GLFWwindow*`, so any GLFW function can be used on it:

```cpp
glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_FALSE);
```

GLIM's own functions that take the handle (`gl::Mouse::SetPosition(window, ...)`) accept this conversion too.

## Member reference

| Member | Notes |
|---|---|
| `Window()` | Default constructor, nothing created |
| `Window(w, h, title, mode, style, state)` | Creates the window |
| `void Create(w, h, title, mode, style, state)` | Creates the window on a default-constructed object |
| `bool IsOpen() const` | |
| `std::optional<Event> PollEvents()` | |
| `void Clear(Color, bool)` / `void Display()` / `void Close()` | |
| `void SetSize(Vector2u)` / `GetSize()` / `GetFramebufferSize()` | |
| `void SetPosition(Vector2i)` / `Vector2i GetPosition() const` | |
| `void SetTitle(const std::string&)` / `SetMetadata(const std::string&)` | |
| `void SetMouseVisible(bool)` / `SetMouseCaptured(bool)` / `bool IsMouseCaptured() const` | |
| `void SetOpacity(float)` / `SetAlwaysOnTop(bool)` / `SetBorderless(bool)` / `RequestAttention()` | |
| `void SetFramerateLimit(unsigned int)` | |
| `void SetVsync(bool)` / `bool GetVsync() const` | |
| `void SetKeyRepeatEnabled(bool)` | |
| `void SetFullscreen(bool)` / `ToggleFullscreen()` / `bool GetFullscreen() const` | |
| `void Maximize()` / `Minimize()` / `Restore()` | |
| `void SetAspect(unsigned int, unsigned int)` / `SetLimits(Vector2u, Vector2u)` | |
| `operator GLFWwindow*() const` | |
