# Textures

GLIM has these texture classes, each for a different job:

| Class | Use it for |
|---|---|
| `gl::Image` | Pixels in CPU memory: load, resize, convert, then upload |
| `gl::Texture` | An image loaded from a file or an `Image`, sampled in shaders as `sampler2D` |
| `gl::TextureArray` | Many same-sized images in one texture, sampled as `sampler2DArray` |
| `gl::GpuTexture` | A writable floating-point image for [compute shaders](ssbo-compute.md) |
| `gl::CubemapTexture` | A cube map (skybox, reflections) loaded from a single image |

To draw *into* a texture, see [RenderTarget](render-target.md).

## Texture

```cpp
gl::Texture texture(0);                                // 0 = texture unit
if (!texture.LoadFromFile("assets/crate.png")) {
    // file missing or unsupported, reason is on std::cerr
}
```

The constructor argument is the **texture unit** this texture binds to (its "binding"). A shader's `sampler2D` reads from a unit, so you connect them in three steps:

```cpp
// 1. choose the unit when creating (or later with SetBinding)
gl::Texture texture(0);
(void)texture.LoadFromFile("assets/crate.png");

// 2. each frame: bind the texture to its unit
texture.Bind();

// 3. tell the sampler which unit to read, once
shader.SetUniform<int>("u_Texture", 0);
```

```glsl
uniform sampler2D u_Texture;
in vec2 v_UV;
out vec4 FragColor;
void main() { FragColor = texture(u_Texture, v_UV); }
```

For several textures use different units (`0`, `1`, ...), bind each, and give each sampler its unit number.

### Behaviour

- Supported images: whatever `stb_image` reads (PNG, JPG, BMP, TGA, ...), with 1 to 4 channels.
- The image is **flipped vertically** on load, so texture coordinate `(0, 0)` is the bottom-left corner of the picture.
- Mipmaps are generated.
- Rows are read with 1-byte alignment, so images with 1 or 3 channels load correctly at any width.
- Defaults are **repeat on** and **smoothing off** (nearest-neighbour filtering), which suits pixel art. Switch on smoothing for photos.
- Loading again on the same object replaces the old image.

```cpp
texture.SetSmooth(true);      // linear + mipmap filtering
texture.SetRepeated(false);   // clamp to edge instead of tiling
```

### Members

| Member | Description |
|---|---|
| `Texture()` / `Texture(unsigned int binding)` | Create, optionally with the texture unit |
| `bool LoadFromFile(path)` | `[[nodiscard]]`. `false` if the file can't be read, with `[TEXTURE ERROR]` on `std::cerr` |
| `void Bind() const` | Activate its unit and bind it. Asserts if nothing is loaded. |
| `void SetBinding(unsigned int)` / `GetBinding()` | The texture unit |
| `void SetSmooth(bool)` | Linear filtering with mipmaps vs nearest |
| `void SetRepeated(bool)` | Repeat vs clamp to edge |
| `void Clear(glm::vec4 color = (0,0,0,1))` | Fill with a color (`glClearTexImage`) |
| `unsigned int GetId() const` | The OpenGL texture object |

### Complete textured sprite

```cpp
gl::Shader shader(
    R"(
        #version 460 core

        layout(location = 0) in vec2 a_Position;
        layout(location = 1) in vec2 a_UV;

        uniform mat4 u_Camera;

        out vec2 v_UV;

        void main() {
            v_UV = a_UV;
            gl_Position = u_Camera * vec4(a_Position, 0.0, 1.0);
        }
    )",

    R"(
        #version 460 core

        in vec2 v_UV;

        uniform sampler2D u_Texture;

        out vec4 FragColor;

        void main() {
            FragColor = texture(u_Texture, v_UV);
        }
    )"
);

gl::Texture sprite(0);
if (!sprite.LoadFromFile("assets/player.png")) return 1;

gl::VertexArray quad(gl::PrimitiveType::Triangles);
quad.PushLayout<float>(2);   // position
quad.PushLayout<float>(2);   // uv
quad.Append(
    100.f, 100.f, 0.f, 1.f,
    164.f, 100.f, 1.f, 1.f,
    164.f, 164.f, 1.f, 0.f,
    100.f, 100.f, 0.f, 1.f,
    164.f, 164.f, 1.f, 0.f,
    100.f, 164.f, 0.f, 0.f
);

shader.SetUniform<int>("u_Texture", 0);

// each frame
shader.SetUniform("u_Camera", camera);
sprite.Bind();
quad.Draw();
```

Transparent PNGs work because alpha blending is enabled.

## GpuTexture

A 32-bit float RGBA image (`GL_RGBA32F`) bound as a **read/write image** for compute shaders, such as a simulation grid or a compute-shader-generated picture.

```cpp
gl::GpuTexture image(0);       // image unit 0
image.Create(1280, 720);       // zero-filled
image.Bind();                  // binds it as image unit 0, read/write
image.Clear(glm::vec4(0.f));
```

```glsl
layout(rgba32f, binding = 0) uniform image2D u_Image;
// in main(): imageStore(u_Image, ivec2(gl_GlobalInvocationID.xy), vec4(1.0, 0.0, 0.0, 1.0));
```

| Member | Description |
|---|---|
| `GpuTexture()` / `GpuTexture(unsigned int binding)` | The binding is the **image** unit |
| `void Create(width, height)` | (Re)create, zero-filled |
| `void Bind() const` | Bind as a read/write image at its binding |
| `void SetBinding(unsigned int)` / `GetBinding()` | |
| `void Clear(glm::vec4)` | Fill with a color |
| `void SetSmooth(bool)`, `void SetRepeated(bool)` | Sampler state |
| `unsigned int GetId() const` | |

After a compute shader writes to it, use [`gl::Barrier(gl::BarrierType::Image)`](ssbo-compute.md#memory-barriers) before reading the results elsewhere.

## CubemapTexture

Loads all six faces from **one image in a horizontal cross layout**, 4 faces wide and 3 tall:

```text
          [ +Y ]
[ -X ]  [ +Z ]  [ +X ]  [ -Z ]
          [ -Y ]
```

Each face is `width / 4` by `height / 3` pixels.

```cpp
gl::CubemapTexture sky(1);                    // texture unit 1
if (!sky.LoadFromFile("assets/sky_cross.png")) return 1;

sky.Bind();
shader.SetUniform<int>("u_Skybox", 1);
```

```glsl
uniform samplerCube u_Skybox;
// vec4 color = texture(u_Skybox, direction);
```

| Member | Description |
|---|---|
| `CubemapTexture()` / `CubemapTexture(unsigned int binding)` | Texture unit |
| `bool LoadFromFile(path)` | `[[nodiscard]]`. `false` on failure, with `[TEXTURE ERROR]` on `std::cerr` |
| `void Bind() const` | Activate its unit and bind as a cube map |
| `void SetBinding(unsigned int)` / `GetBinding()` | |
| `void SetSmooth(bool)` | Linear vs nearest (no mipmaps) |
| `unsigned int GetId() const` | |

## Image

Pixels held in CPU memory, 1 to 4 channels of 8 bits. Rows start at the **bottom**, like OpenGL.

```cpp
gl::Image image;
if (!image.LoadFromFile("assets/crate.png")) return 1;   // flip = true by default

image.Convert(4);          // to RGBA
image.Resize(512, 512);    // bilinear

gl::Texture texture(0);
(void)texture.LoadFromImage(image);
```

| Member | Description |
|---|---|
| `bool LoadFromFile(path, bool flip = true)` | `[[nodiscard]]`. `[IMAGE ERROR]` on `std::cerr` on failure |
| `void Create(width, height, channels = 4, value = 0)` | Filled with `value` |
| `void Resize(width, height)` | Bilinear |
| `void Convert(unsigned int channels)` | Gray expands to RGB, missing alpha is opaque |
| `Empty()`, `GetWidth()`, `GetHeight()`, `GetChannels()`, `GetData()` | Raw pixels are row-major |

## TextureArray

Many images of one size stored as the layers of one texture, so a shader picks a layer by index. This is the way to give every material in a scene its own texture without a binding per texture.

```cpp
gl::TextureArray textures(3);                       // texture unit 3
if (!textures.Create(1024, 1024, 16)) return 1;     // 16 layers, RGBA8

textures.SetLayerFromFile(0, "assets/brick.png");   // converted and resized to 1024x1024
textures.SetLayer(1, image);

textures.Bind();
shader.SetUniform<int>("u_Textures", 3);
```

```glsl
uniform sampler2DArray u_Textures;
// vec4 color = texture(u_Textures, vec3(uv, layer));
```

| Member | Description |
|---|---|
| `TextureArray()` / `TextureArray(unsigned int binding)` | Texture unit |
| `bool Create(width, height, layers, bool mipmaps = false)` | `[[nodiscard]]`. Layers start transparent |
| `bool SetLayer(layer, Image)` | Converted to RGBA and resized to fit. `false` for a bad layer or empty image |
| `bool SetLayerFromFile(layer, path)` | `[[nodiscard]]` |
| `void Bind() const` | |
| `void SetSmooth(bool)`, `void SetRepeated(bool)` | Linear and repeat by default |
| `GetId()`, `GetWidth()`, `GetHeight()`, `GetLayers()`, `GetBinding()` | |

## Bindless handles

`Texture` and `TextureArray` can be sampled without a texture unit through `ARB_bindless_texture`. It is not on every GPU, so check first.

```cpp
if (gl::Texture::IsBindlessSupported()) {
    texture.SetSmooth(true);                           // set sampler state first, it locks
    std::uint64_t handle = texture.GetBindlessHandle();  // made resident, 0 on failure
    // upload the handle in a buffer and read it as a sampler2D (needs #extension GL_ARB_bindless_texture : require)
}
```

| Member | Description |
|---|---|
| `static bool IsBindlessSupported()` | |
| `std::uint64_t GetBindlessHandle()` | Created and made resident on the first call, then cached |
| `void ReleaseBindless()` | Made non-resident. Done automatically on destruction or reload |

All texture classes are move-only.
