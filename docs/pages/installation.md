# Installation and linking

GLIM is a static library plus a header folder. This page lists what you need, how the include paths must look, and how to compile and link on common setups.

## Requirements

| Requirement | Details |
|---|---|
| Compiler | C++20 (GLIM uses concepts and designated initializers). GCC 11+, Clang 14+ or MSVC 2022 are fine. |
| GPU / driver | OpenGL **4.6** core profile. GLIM requests exactly this version, so a GPU or driver that tops out lower will fail to open a window. |
| OS | Windows is the primary target. Linux builds the same way. macOS is **not** supported: Apple's OpenGL stops at version 4.1. |

## Dependencies

| Library | Used for | Header path GLIM expects |
|---|---|---|
| [GLEW](https://glew.sourceforge.net/) | OpenGL function loading | `GL/glew.h` |
| [GLFW](https://www.glfw.org/) **3.4 or newer** | Window, context, input | `GLFW/glfw3.h` |
| [GLM](https://github.com/g-truc/glm) | Matrices (header-only) | `glm/glm.hpp` |
| [stb_image](https://github.com/nothings/stb) | Image loading | `STB/stb_image.h` |
| [minimp3](https://github.com/lieff/minimp3) | MP3 decoding | `MMP3/minimp3_ex.h` |
| [OpenAL](https://www.openal.org/) (OpenAL Soft) | Audio | `AL/al.h`, `AL/alc.h` |

> [!NOTE]
> `STB` and `MMP3` are folder names GLIM's sources include from. Put `stb_image.h` in a folder called `STB`, and `minimp3.h` plus `minimp3_ex.h` in a folder called `MMP3`, anywhere on your include path.

If you never use audio you can leave out OpenAL and minimp3 by not compiling the files in `src/Audio/` and not including `GLIM/Audio.hpp`.

## Project layout

```text
GLIM/
  include/GLIM/...     <- add this folder to your include path
  src/...              <- compile these into libglim
```

In your own code you always include with the `GLIM/` prefix:

```cpp
#include "GLIM/Graphics.hpp"   // window, shader, vertex array, cameras, textures, plus all of System
#include "GLIM/Audio.hpp"      // Sound, Music (AudioDevice comes with them)
#include "GLIM/Widgets/Textbox.hpp"
```

`GLIM/Graphics.hpp` already includes the whole `System` module (vectors, input, clock, profiler, shapes, clipboard), so one include is enough for most programs.

## Step 1: build the library

Compile every `.cpp` under `src/` and archive the objects into `libglim.a`. With MinGW on Windows, run this from the GLIM folder (adjust the `-I` paths to where your dependencies live):

```bash
mkdir -p build
g++ -std=c++20 -O2 -c -Iinclude -IC:/libs/include src/Graphics/*.cpp src/System/*.cpp src/Audio/*.cpp src/Widgets/*.cpp
ar rcs build/libglim.a *.o
```

> [!NOTE]
> `src/Graphics/Texture.cpp` defines `STB_IMAGE_IMPLEMENTATION` and `src/Audio/Audio.cpp` defines `MINIMP3_IMPLEMENTATION`. Don't define those macros again in your own code, or the linker will report duplicate symbols.

### Optional: CMake

GLIM does not ship a build file. If you prefer CMake, this is a starting point (adjust the dependency lookups to your setup):

```cmake
cmake_minimum_required(VERSION 3.20)
project(glim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(OpenAL REQUIRED)
find_package(glm REQUIRED)

file(GLOB_RECURSE GLIM_SOURCES src/*.cpp)
add_library(glim STATIC ${GLIM_SOURCES})
target_include_directories(glim PUBLIC include)
# also add the folder that contains STB/ and MMP3/ here:
# target_include_directories(glim PUBLIC path/to/third_party)
target_link_libraries(glim PUBLIC glfw GLEW::GLEW OpenAL::OpenAL glm::glm)
```

Then in your project: `add_subdirectory(GLIM)` and `target_link_libraries(my_app PRIVATE glim)`.

## Step 2: compile and link your program

Add `GLIM/include` to the include path, link `libglim` first, then its dependencies.

**Windows (MinGW):**

```bash
g++ -std=c++20 main.cpp -o app.exe -IGLIM/include -Ithird_party/include -Lbuild -Lthird_party/lib \
    -lglim -lopengl32 -lglew32 -lgdi32 -lglfw3 -lOpenAL32
```

**Linux (typical flags, adjust to your distro):**

```bash
g++ -std=c++20 main.cpp -o app -IGLIM/include -Lbuild -lglim -lGLEW -lglfw -lGL -lopenal -pthread
```

Library order matters for GNU linkers: `-lglim` must come **before** the libraries it depends on.

If you don't use audio, drop `-lOpenAL32` / `-lopenal`, but only if you also left out `src/Audio/` when building the library.

## Step 3: working directory

Textures, sounds and shader files (`LoadFromFile`) are loaded with **relative paths**, resolved against the *working directory* of the running program, not the location of the `.exe`. Shaders written as strings in your code don't depend on it.

## Check it works

Copy the [empty window boilerplate](bp-window.md), build it, and run it. You should get a dark window whose title shows the FPS. If the window fails to open, see [Troubleshooting](troubleshooting.md).

## Debug and release builds

`assert` checks (zero-length `Normalize()`, using a texture or shader before loading, missing vertex layout, ...) are active in debug builds and compiled out when `NDEBUG` is defined. Everything else, including shader error reporting, behaves the same in both.
