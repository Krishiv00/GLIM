# Using raw OpenGL

GLIM is a convenience layer, not an environment you have to work inside. It wraps the common cases so you don't have to write the setup yourself, and everything else in OpenGL stays available: the same context, the same objects, in the same program. Whatever GLIM doesn't wrap is not a limitation of GLIM. Anything you can do with OpenGL, you can do next to it.

## What you already have

Including `GLIM/Graphics.hpp` pulls in `GL/glew.h`, `GLFW/glfw3.h` and GLM, so every OpenGL 4.6 function and every GLFW function is available. GLIM's objects expose their raw handles:

| GLIM object | Raw handle |
|---|---|
| `Window` | converts implicitly to `GLFWwindow*` |
| `Shader`, `ComputeShader` | `GetId()`: the program object |
| `Texture`, `GpuTexture`, `CubemapTexture` | `GetId()`: the texture object |
| `RenderTarget` | `GetId()`: the color texture (the framebuffer is private) |
| `SSBO` | `GetId()`: the buffer object |

So you can mix freely:

```cpp
shader.Use();
glUniform4f(glGetUniformLocation(shader.GetId(), "u_Color"), 1.f, 0.f, 0.f, 1.f);

glBindTexture(GL_TEXTURE_2D, texture.GetId());
glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8.f);
```

> [!NOTE]
> The old OpenGL 1.1 functions (`glViewport`, `glEnable`, `glBlendFunc`, `glClear`, ...) come from Windows' `opengl32`, not from GLIM. If you call them directly in a dev (DLL) build, add `-lopengl32` after the GLIM libraries. Static release builds already include it.

## Rules for mixing

1. **Same thread, same context.** OpenGL calls must happen on the thread that created the window.
2. **Don't delete GLIM-owned objects.** If you call `glDeleteProgram(shader.GetId())`, the destructor will delete it again. Let GLIM free what GLIM created.
3. **Destroy your own objects before the `Window`.** Anything you create with raw OpenGL must be deleted while the context still exists, so before `main` returns and the window is destroyed. A small RAII struct or deleting at the end of `main` works.
4. **Restore the state you changed.** GLIM assumes the defaults in [Core concepts](concepts.md#state-glim-sets-up). If you change viewport, blending, culling, depth function or polygon mode, set it back when you are done with it.
5. **GLIM re-binds what it needs.** `VertexArray::Draw`, `Texture::Bind` and `SetUniform` bind their own objects, so leaving some other VAO or texture bound is safe.
6. **Programs bound with raw OpenGL.** `Shader::Use()` does nothing when GLIM already thinks that shader is bound. After calling `glUseProgram` yourself, call `gl::Shader::InvalidateBinding()` so the next `Use()` (or `SetUniform`) binds again.

## Example: uniform buffer

`SetUniform` sets single uniforms. For a block of data shared by several shaders, make a uniform buffer yourself and use it next to GLIM shaders:

```cpp
struct Lights { glm::vec4 positions[4]; glm::vec4 colors[4]; };

GLuint ubo;
glCreateBuffers(1, &ubo);
glNamedBufferData(ubo, sizeof(Lights), &lights, GL_DYNAMIC_DRAW);
glBindBufferBase(GL_UNIFORM_BUFFER, 1, ubo);          // binding point 1

// in GLSL: layout(std140, binding = 1) uniform Lights { vec4 positions[4]; vec4 colors[4]; };

// update, and delete before the window is destroyed
glNamedBufferSubData(ubo, 0, sizeof(Lights), &lights);
glDeleteBuffers(1, &ubo);
```

## Example: render target with depth

`RenderTarget` is color-only. For a depth-tested offscreen 3D pass, create a framebuffer yourself:

```cpp
GLuint fbo, color, depth;
glCreateFramebuffers(1, &fbo);
glCreateTextures(GL_TEXTURE_2D, 1, &color);
glTextureStorage2D(color, 1, GL_RGBA8, 1280, 720);
glCreateRenderbuffers(1, &depth);
glNamedRenderbufferStorage(depth, GL_DEPTH_COMPONENT24, 1280, 720);
glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, color, 0);
glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);

// render
glBindFramebuffer(GL_FRAMEBUFFER, fbo);
glViewport(0, 0, 1280, 720);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
// ... draw the 3D scene with GLIM objects ...
glBindFramebuffer(GL_FRAMEBUFFER, 0);
// restore the viewport to the window's framebuffer size
```

The `color` texture can then be sampled with `glBindTextureUnit(0, color)` in a post-processing pass.

## Example: render state toggles

```cpp
glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);   // wireframe on
// draw
glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);   // and back off

glLineWidth(2.f);
glEnable(GL_SCISSOR_TEST); glScissor(x, y, w, h);   // clip drawing to a rectangle
glDepthFunc(GL_LEQUAL);                              // e.g. for skyboxes drawn last
glDisable(GL_CULL_FACE);                             // draw both sides of a mesh
```

## Example: GLFW features GLIM doesn't wrap

```cpp
glfwSetWindowAttrib(window, GLFW_RESIZABLE, GLFW_FALSE);
const char* keyName = glfwGetKeyName(GLFW_KEY_W, 0);                // name of a key on the user's layout
glfwSetWindowTitle(window, "custom title");
glfwSetWindowCloseCallback(window, [](GLFWwindow* w) { /* ask before closing */ });
```

> [!WARNING]
> GLIM sets its own GLFW callbacks (keyboard, mouse, resize, focus, text, scroll, file drop) on the window. Setting one of these yourself replaces GLIM's, so those events stop arriving. Callbacks GLIM doesn't use (close, window refresh) are safe.
