# RenderTarget

A `gl::RenderTarget` is a texture you can draw **into**, so a later pass can read it.

```cpp
gl::RenderTarget target;
if (!target.Create(1280, 720, gl::RenderTarget::Format::RGBA8)) return 1;
```

## Creating

```cpp
bool Create(unsigned int width, unsigned int height, Format format, bool mipmaps = false, bool depth = false);
```

| `Format` | Stores |
|---|---|
| `RGBA8` | 4 channels, 8 bits each, 0..1 |
| `RG16F` | 2 channels, 16-bit float, can exceed 1 |

- `mipmaps`: the texture gets a full mip chain. Fill it with `GenerateMipmaps()` after drawing.
- `depth`: the target also gets a 24-bit depth buffer, so the depth test works inside it. `Clear()` clears it too.

`Create` returns `false` for a zero size or if OpenGL can't build the framebuffer. It discards any previous contents.

## Drawing into it and reading it back

```cpp
// pass 1: render into the target
target.Bind();
target.Clear(glm::vec4(0.f));
scene.Draw();
gl::RenderTarget::Unbind();

// pass 2: draw a full-screen triangle that samples the target
target.BindTexture(0);
postShader.SetUniform<int>("u_Scene", 0);
fullscreen.DrawEmpty(3);
```

`Bind()` sets the viewport to the target's size and remembers the previous one. `Unbind()` draws into the window again and restores that viewport.

The full-screen triangle vertex shader is on the [VertexArray page](vertex-array.md#drawemptyvertexcount).

## Copying straight to the window

```cpp
target.BlitToWindow();   // copies the whole target to the bottom-left of the window, 1:1
```

The copy is pixel for pixel, with no scaling.

## Resizing

A `RenderTarget` has a fixed size. Call `Create` again to change it.

## Member reference

| Member | Description |
|---|---|
| `bool Create(w, h, Format, bool mipmaps = false, bool depth = false)` | `[[nodiscard]]`. (Re)creates the target. |
| `void Release()` | Free the GPU objects (the destructor does this too) |
| `void Bind() const` | Draw into this target; sets the viewport to its size |
| `static void Unbind()` | Draw into the window again and restore the viewport |
| `void BindTexture(unsigned int unit) const` | Make the target readable on a texture unit |
| `void GenerateMipmaps() const` | Fill the mip chain (only if created with mipmaps) |
| `void Clear(glm::vec4 color = glm::vec4(0.f)) const` | Clear the color attachment, and the depth buffer if there is one |
| `void BlitToWindow() const` | Copy the target to the window, bottom-left origin |
| `unsigned int GetId() const` | The color texture object |
| `unsigned int GetWidth() const` / `GetHeight() const` | |

`RenderTarget` is move-only.
