# Installation and linking

GLIM builds with one command. There is nothing to download or install by hand: GLFW, GLEW, GLM, OpenAL, stb_image and minimp3 are fetched, built and packed into GLIM's own libraries, and their headers sit next to GLIM's. `make` calls `scripts/deps.cmake` for the dependencies and then compiles GLIM itself.

## Requirements

| Requirement | Details |
|---|---|
| OS | Windows. The Makefile uses MinGW-w64. GLIM's code is portable to Linux, but no build script is provided for it yet. macOS is **not** supported: Apple's OpenGL stops at version 4.1. |
| Compiler | MinGW-w64 `g++` with **posix threads**, C++20 or newer (GCC 11+). Builds from [winlibs.com](https://winlibs.com) or MSYS2 are fine. |
| Tools | GNU make 4+ (`make` or `mingw32-make`) and [CMake](https://cmake.org) 3.18+, both on `PATH`. CMake downloads and builds the dependencies; make builds GLIM. |
| Internet | Only the first time, to download the dependencies (about 5 MB). Downloads use `curl` (included with Windows 10 and 11) and are checked against pinned SHA-256 hashes. |
| GPU / driver | OpenGL **4.6** core profile. GLIM requests exactly this version, so a GPU or driver that tops out lower will fail to open a window. |

## Step 1: build GLIM

Open a terminal in the GLIM folder and run:

```bash
make
```

That is the whole build. The first run downloads and builds the dependencies, which takes a few minutes (OpenAL is the slow one); every run after that only recompiles the files you changed. `make deps` builds only the dependencies.

`make clean` removes everything the build produced. The downloaded sources are kept in `third_party/`, so building again doesn't need the internet.

> [!NOTE]
> Put the GLIM `bin` folder on your `PATH`, the same way you would for SFML. The DLLs your dev builds need are there.

### What you get

Each module is a separate library, so you link only what you use. Every module is built both as a DLL and as a static library, so a project can use DLLs while developing and a single static exe when it ships.

| Module | Contents | Dev (DLL) | Release (static) |
|---|---|---|---|
| `system` | vectors, input, clock, profiler, shapes, clipboard | `-lglim-system` | `-lglim-system-s` |
| `graphics` | window, shaders, buffers, textures, cameras. **Needs `system`.** | `-lglim-graphics` | `-lglim-graphics-s` |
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

GLFW, GLEW and OpenAL are inside the GLIM libraries. You never link them yourself, and their headers are in the same `include` folder, so raw `glfw*`, `gl*` and `al*` calls just work (see [Raw OpenGL](raw-opengl.md)).

## Step 2: compile and link your program

You always need two paths, `-IGLIM/include` and `-LGLIM/lib`, and the libraries of the modules you use. List the modules your code calls into (like SFML): a program that only opens a window needs `graphics` and `system`.

**Dev build: DLLs** (fast to link, needs `GLIM/bin` on `PATH` to run):

```bash
g++ -std=c++20 main.cpp -o app.exe -IC:/GLIM/include -LC:/GLIM/lib -lglim-graphics -lglim-system
```

**Release build: static** (one exe, no GLIM DLLs, no GLFW/GLEW/OpenAL files to ship):

```bash
g++ -std=c++20 -O3 -DNDEBUG main.cpp -o app.exe -IC:/GLIM/include -LC:/GLIM/lib -static -s -mwindows -lglim-graphics-s -lglim-system-s
```

Add `-lglim-audio` / `-lglim-audio-s` for sound and `-lglim-widgets` / `-lglim-widgets-s` for widgets. The static libraries already contain the Windows libraries they need (`opengl32`, `gdi32`, ...), so those are not listed either.

If your own code calls OpenGL functions directly (`glViewport`, `glEnable`, `glBlendFunc`, ...), add `-lopengl32` after the GLIM libraries in a dev (DLL) build. Those older OpenGL functions come from Windows, not from GLIM. Everything newer goes through GLEW, which is already inside `graphics`.

A ready-made project Makefile with a dev build, a release build and asset copying is in [`templates/Makefile`](../../templates/Makefile). Set `GLIM_DIR` and `GLIM_MODULES` at the top and it is done.

In your own code you always include with the `GLIM/` prefix:

```cpp
#include "GLIM/Graphics.hpp"   // window, shader, vertex array, cameras, textures, plus all of System
#include "GLIM/Audio.hpp"      // Sound, Music (AudioDevice comes with them)
#include "GLIM/Widgets/Textbox.hpp"
```

`GLIM/Graphics.hpp` already includes the whole `System` module (vectors, input, clock, profiler, shapes, clipboard), so one include is enough for most programs.

## Step 3: working directory

Textures, sounds and shader files (`LoadFromFile`) are loaded with **relative paths**, resolved against the *working directory* of the running program, not the location of the `.exe`. Shaders written as strings in your code don't depend on it.

## Check it works

Copy the [empty window boilerplate](bp-window.md), build it, and run it. You should get a dark window whose title shows the FPS. If the window fails to open, see [Troubleshooting](troubleshooting.md).

## Debug and release builds

`assert` checks (zero-length `Normalize()`, using a texture or shader before loading, missing vertex layout, ...) inside GLIM's compiled code are active in the DLLs (the dev libraries) and compiled out of the static libraries (the release libraries). Asserts in GLIM's headers follow your own program's `NDEBUG`. Everything else, including shader error reporting, behaves the same in both.

## What the build does not do

- **Don't define `STB_IMAGE_IMPLEMENTATION` or `MINIMP3_IMPLEMENTATION` yourself.** GLIM's sources already do, and the libraries contain the result.
- **Don't link GLFW, GLEW or OpenAL on top of GLIM.** A second copy would clash with the one inside GLIM.
- **The dependency versions are pinned in `scripts/deps.cmake`** (GLFW 3.4, GLEW 2.2.0, GLM 1.0.1, OpenAL Soft 1.24.3). To change one, edit its version and hash near the top of that file and run `make` again.
