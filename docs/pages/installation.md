# Installation and linking

GLIM builds with one command. GLFW, GLEW, GLM, OpenAL, stb_image and minimp3 are fetched, built and packed into GLIM's own libraries, and their headers sit next to GLIM's. `make` runs `scripts/deps.cmake` for the dependencies, then compiles GLIM.

## Requirements

| Requirement | Details |
|---|---|
| OS | **Windows only.** The Makefile uses MinGW-w64 and the clipboard uses the Windows API. Linux and macOS are not supported (macOS OpenGL stops at 4.1). |
| Compiler | MinGW-w64 `g++` with **posix threads**, C++20 or newer (GCC 11+). Builds from [winlibs.com](https://winlibs.com) or MSYS2 are fine. |
| Tools | GNU make 4+ (`make` or `mingw32-make`) and [CMake](https://cmake.org) 3.18+, both on `PATH`. CMake downloads and builds the dependencies; make builds GLIM. |
| Internet | Only the first time, to download the dependencies (about 5 MB). Downloads use `curl` (included with Windows 10 and 11) and are checked against pinned SHA-256 hashes. |
| GPU / driver | OpenGL **4.6** core profile. GLIM requests exactly this version, so a GPU or driver that tops out lower will fail to open a window. |

## Step 1: build GLIM

Open a terminal in the GLIM folder and run:

```bash
make
```

The first run downloads and builds the dependencies (a few minutes, OpenAL is the slow one). Later runs only recompile changed files. `make deps` builds only the dependencies.

`make clean` removes everything the build produced. Downloaded sources stay in `third_party/`, so rebuilding needs no internet.

> [!NOTE]
> Put the GLIM `bin` folder on your `PATH`, like SFML. Dev builds need the DLLs in it.

### What you get

Each module is a separate library, built as a DLL and as a static library: DLLs while developing, a single static exe when shipping.

| Module | Contents | Dev (DLL) | Release (static) |
|---|---|---|---|
| `system` | vectors, angles, colors, clock, profiler, shapes, window, events, input, clipboard | `-lglim-system` | `-lglim-system-s` |
| `graphics` | shaders, buffers, images, textures, cameras, fonts, text, model loading. **Needs `system`.** | `-lglim-graphics` | `-lglim-graphics-s` |
| `audio` | `Sound`, `Music`, `AudioDevice` | `-lglim-audio` | `-lglim-audio-s` |
| `widgets` | `Textbox`. **Needs `system`.** | `-lglim-widgets` | `-lglim-widgets-s` |

```text
GLIM/
  include/    GLIM/ plus GLFW/, GL/, glm/, AL/, STB/, MMP3/   <- the one include path you need
  lib/        import libraries (-lglim-graphics) and static libraries (-lglim-graphics-s)
  bin/        the DLLs
  src/        GLIM's sources
  scripts/    deps.cmake, which downloads and builds the dependencies
```

GLFW, GLEW and OpenAL are inside the GLIM libraries. Never link them yourself. Their headers are in the same `include` folder, so raw `glfw*`, `gl*` and `al*` calls work (see [Raw OpenGL](raw-opengl.md)).

## Step 2: compile and link your program

Always needed: `-IGLIM/include`, `-LGLIM/lib` and the libraries of the modules you use. A program that only opens a window needs `graphics` and `system`.

**Dev build: DLLs** (fast to link, needs `GLIM/bin` on `PATH` to run):

```bash
g++ -std=c++20 main.cpp -o app.exe -IC:/GLIM/include -LC:/GLIM/lib -lglim-graphics -lglim-system
```

**Release build: static** (one exe, no GLIM DLLs, no GLFW/GLEW/OpenAL files to ship):

```bash
g++ -std=c++20 -O3 -DNDEBUG main.cpp -o app.exe -IC:/GLIM/include -LC:/GLIM/lib -static -s -mwindows -lglim-graphics-s -lglim-system-s
```

Add `-lglim-audio` / `-lglim-audio-s` for sound and `-lglim-widgets` / `-lglim-widgets-s` for widgets. The static libraries already contain the Windows libraries they need (`opengl32`, `gdi32`, ...).

If your code calls OpenGL functions directly (`glViewport`, `glEnable`, `glBlendFunc`, ...), add `-lopengl32` after the GLIM libraries in a dev (DLL) build. Those older functions come from Windows. Everything newer goes through GLEW, which is inside `graphics`.

Include with the `GLIM/` prefix:

```cpp
#include "GLIM/Graphics.hpp"   // shader, vertex array, cameras, images, textures, models, plus all of System
#include "GLIM/Audio.hpp"      // Sound, Music (AudioDevice comes with them)
#include "GLIM/Widgets/Textbox.hpp"
```

`GLIM/System.hpp` holds the core types and the platform layer: vectors, angles, colors, clock, profiler, shapes, window, events, input and clipboard. `GLIM/Graphics.hpp` is the OpenGL objects (shaders, buffers, textures, models, cameras) and includes all of `System`.

## Step 3: working directory

`LoadFromFile` paths are relative to the **working directory** of the running program, not the `.exe`. Shaders written as strings don't depend on it.

## Check it works

Build the [empty window boilerplate](bp-window.md). You should get a dark window with the FPS in the title. If it fails to open, see [Troubleshooting](troubleshooting.md).

## Debug and release builds

`assert` checks (zero-length `Normalize()`, unloaded texture or shader, missing vertex layout, window not created, ...) in GLIM's compiled code are active in the DLLs and compiled out of the static libraries. Asserts in GLIM's headers follow your program's `NDEBUG`. Everything else, including error reporting, is the same in both.

## What the build does not do

- **Don't define `STB_IMAGE_IMPLEMENTATION` or `MINIMP3_IMPLEMENTATION` yourself.** GLIM's sources already do, and the libraries contain the result.
- **Don't link GLFW, GLEW or OpenAL on top of GLIM.** A second copy would clash with the one inside GLIM.
- **The dependency versions are pinned in `scripts/deps.cmake`** (GLFW 3.4, GLEW 2.2.0, GLM 1.0.1, OpenAL Soft 1.24.3). To change one, edit its version and hash near the top of that file and run `make` again.
