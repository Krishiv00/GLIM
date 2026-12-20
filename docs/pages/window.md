# Window

`gl::Window` creates the OS window and the OpenGL context, runs the event queue and presents frames.

```cpp
#include "GLIM/System.hpp"   // Window.hpp, Event.hpp, Color.hpp and VideoMode.hpp come with it (GLIM/Graphics.hpp includes it too)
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

To create it later (for example as a class member), default-construct and call `Create` with the same arguments:

```cpp
gl::Window window;
window.Create(1280, 720, "My App", gl::Mode::Mode2D);
```

Creation throws `std::runtime_error` if GLFW or GLEW fail to initialise, or if no OpenGL 4.6 core context can be made. The window is centred on the primary monitor and shown once it is set up. Calling `Create` on a window that already exists destroys the old one first.

`Window` is move-only. Destroying a window terminates GLFW and the OpenGL context, so create it before any other GLIM object that owns GPU resources and destroy it last. See [Core concepts](concepts.md#ownership-and-lifetime).

## Modes

| `gl::Mode` | OpenGL setup |
|---|---|
| `Mode2D` | Depth test off, face culling off |
| `Mode3D` | Depth test on, back-face culling on (counter-clockwise = front) |

Both modes enable alpha blending and `GL_PROGRAM_POINT_SIZE`. The mode is applied once, at creation, and everything it sets can be changed afterwards with raw OpenGL. Neither mode touches the cursor.

## Style and state

| Enum | Values |
|---|---|
| `gl::Style` | `Default`: resizable. `Close`: fixed size. |
| `gl::State` | `Windowed`, `Fullscreen` (primary monitor) |

```cpp
gl::Window fixed(800, 600, "Fixed size", gl::Mode::Mode2D, gl::Style::Close);
gl::Window full(1920, 1080, "Fullscreen", gl::Mode::Mode3D, gl::Style::Default, gl::State::Fullscreen);
```

## Main loop

| Method | Description |
|---|---|
| `bool IsOpen() const` | `false` once the window was closed |
| `std::optional<Event> PollEvents()` | Next event, or `std::nullopt` when the queue is empty. See [Events](events.md). `[[nodiscard]]` |
| `void Clear(Color color = Color::Black, bool clearDepth = true)` | Clear the color buffer and, unless `clearDepth` is `false`, the depth buffer |
| `void Display()` | Swap buffers, then wait to meet the framerate limit if one is set |
| `void Close()` | Close the window. `IsOpen()` turns `false`. |

`PollEvents()` only asks the OS for new events when its queue is empty.

## Closing

By default the close button (or Alt+F4) closes the window: `IsOpen()` turns `false` and no event is sent.

`CaptureCloseEvent(true)` changes that: the window stays open and `PollEvents()` returns `Event::Closed` instead. The window closes when you call `Close()`.

```cpp
window.CaptureCloseEvent(true);

while (window.IsOpen()) {
    while (const std::optional<gl::Event> event = window.PollEvents()) {
        if (event->Is<gl::Event::Closed>()) {
            if (!unsavedChanges || askToDiscard()) window.Close();
        }
    }
}
```

- `Close()` never produces a `Closed` event.
- With capture on, a window whose events aren't polled can't be closed by the user.
- Setting survives `Create` and moves.

## Framerate and vsync

| Method | Description |
|---|---|
| `void SetVsync(bool vsync)` | Sync buffer swaps to the monitor refresh rate. Off by default. |
| `bool GetVsync() const` | Current setting |
| `void SetFramerateLimit(unsigned int fps)` | Cap the framerate. `0` removes the cap. |

The limiter sleeps until about 2 ms before the frame is due and spins for the rest. The sleep is only as precise as the OS timer, so on a coarse Windows timer a frame can occasionally overshoot.

## Title and metadata

| Method | Description |
|---|---|
| `void SetTitle(const std::string&)` | Replace the whole title |
| `void SetMetadata(const std::string&)` | Keep the title up to the first `" | "` and append `" | <metadata>"` |

```cpp
window.SetTitle("My App");
window.SetMetadata("FPS: 144");   // "My App | FPS: 144"
window.SetMetadata("FPS: 143");   // "My App | FPS: 143"
```

## Size, position and state

| Method | Description |
|---|---|
| `Vector2u GetSize() const` | Window size in screen coordinates |
| `float GetAspect() const` | Aspect ratio of the window (width / height) |
| `Vector2u GetFramebufferSize() const` | Drawable area in pixels. Differs from `GetSize()` on scaled (HiDPI) screens. The `Resized` event and the viewport use this. |
| `void SetSize(Vector2u)` | Resize |
| `Vector2i GetPosition() const` | Top-left corner on the desktop |
| `void SetPosition(Vector2i)` | Move |
| `void SetFullscreen(bool)` | Fullscreen (primary monitor, desktop resolution) or windowed. The windowed size and position are restored. |
| `void ToggleFullscreen()` | Flip the fullscreen state |
| `bool GetFullscreen() const` | Current state |
| `void Maximize()` / `Minimize()` / `Restore()` | Maximize, iconify, undo either |

`SetVsync`, `SetFullscreen` and `Clear` assert that the window was created.

### Aspect ratio and size limits

| Method | Description |
|---|---|
| `void SetAspect(unsigned int num, unsigned int denom)` | Lock the aspect ratio while resizing. `0` in either argument removes the lock. |
| `void SetLimits(Vector2u minSize, Vector2u maxSize)` | Smallest and largest resize size. `0` in a component means no limit there. |

```cpp
window.SetAspect(16, 9);
window.SetLimits(gl::Vector2u(640, 360), gl::Vector2u(0, 0));   // at least 640x360, no maximum
```

## Appearance and attention

| Method | Description |
|---|---|
| `void SetOpacity(float)` | `0` invisible, `1` opaque. Clamped. |
| `void SetAlwaysOnTop(bool)` | Keep above all other windows |
| `void SetBorderless(bool)` | Remove or restore the title bar and border |
| `void RequestAttention()` | Flash the taskbar icon until the window is focused |

## Mouse cursor and key repeat

| Method | Description |
|---|---|
| `void SetMouseVisible(bool)` | Show the cursor over the window. `true` by default. Doesn't lock it. |
| `void SetMouseCaptured(bool)` | `true`: hide and lock the cursor, `MouseMoved` keeps reporting movement (raw motion where supported). `false`: release. Made for mouse look. |
| `bool IsMouseCaptured() const` | Whether the cursor is captured |
| `void SetKeyRepeatEnabled(bool)` | `false`: a held key sends one `KeyPressed` instead of repeats. Polled `Keyboard` state is unaffected. |

A captured cursor is always hidden. Releasing it restores the last `SetMouseVisible` value. For mouse look in 3D see [Cameras](cameras.md#mouse-look).

## Desktop video mode

```cpp
gl::VideoMode desktop = gl::VideoMode::GetDesktopMode();
// desktop.Size         -> Vector2u, primary monitor resolution
// desktop.RefreshRate  -> unsigned int, in Hz
```

Call it after a `Window` exists (GLFW must be initialised). Without a monitor it returns zeros.

## Raw GLFW access

`Window` converts implicitly to `GLFWwindow*`:

```cpp
glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_FALSE);
```

GLIM functions that take the handle (`gl::Mouse::SetPosition(window, ...)`) accept it too.
