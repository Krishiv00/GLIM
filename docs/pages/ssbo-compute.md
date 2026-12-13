# SSBO and compute

Shader Storage Buffer Objects (SSBOs) are big read/write buffers a shader can use, and compute shaders are programs that run on the GPU without drawing anything. Together they let you run simulations, particle systems and data processing on the GPU. GLIM wraps buffers (`SSBO`), compute programs (`ComputeShader`) and the memory barriers between them.

```cpp
#include "GLIM/Graphics.hpp"
```

## SSBO

```cpp
std::vector<Particle> particles = ...;

gl::SSBO buffer(0);          // binding point 0
buffer.Upload(particles);    // creates the buffer, uploads, binds it at point 0
```

```glsl
layout(std430, binding = 0) buffer Particles {
    Particle particles[];
};
```

The `binding` number in GLSL must equal the number passed to the `SSBO` constructor (or `SetBinding`).

### Members

| Member | Description |
|---|---|
| `SSBO()` / `SSBO(unsigned int binding)` | Default binding is `0` |
| `void Upload(const void* data, size_t bytes)` | Create or **reallocate** the buffer with this data, then bind it |
| `void Upload(const std::vector<T>& data)` | Same, for a vector |
| `void Allocate(size_t bytes)` | Reserve `bytes`, zero-filled |
| `void Update(const void* data, size_t bytes, size_t offset = 0)` | Overwrite part of the existing buffer without reallocating |
| `void Download(void* data, size_t bytes, size_t offset = 0) const` | Copy data back to the CPU |
| `void Clear()` | Fill the whole buffer with zero |
| `void Bind() const` | Bind to its binding point again |
| `void SetBinding(unsigned int)` / `GetBinding()` | |
| `unsigned int GetId() const` | The raw buffer object |
| `size_t GetSize() const` | Size in bytes |

Which to use:

- `Upload` for the first fill, or when the size changes.
- `Update` for per-frame changes of an existing buffer. It is cheaper because it doesn't reallocate.
- `Download` for reading results back. It waits for the GPU to finish, so don't call it every frame in performance-critical code.

> [!WARNING]
> **Struct layout**: GLSL `std430` rules apply, and they differ from C++. A `vec3` is aligned to 16 bytes, so a C++ struct `{ Vector3f pos; float radius; }` happens to match (the float fills the gap) but `{ Vector3f a; Vector3f b; }` does not. Use `vec4` / `float` padding fields, and `static_assert(sizeof(MyStruct) == expectedSize)` to catch mistakes.

## ComputeShader

```cpp
gl::ComputeShader compute(R"(
    #version 460 core
    layout(local_size_x = 64) in;                   // 64 threads per work group

    struct Particle { vec2 position; vec2 velocity; };
    layout(std430, binding = 0) buffer Particles { Particle particles[]; };

    uniform float u_DeltaTime;
    uniform uint  u_Count;

    void main() {
        uint i = gl_GlobalInvocationID.x;
        if (i >= u_Count) return;                   // needed: the dispatch is rounded up
        particles[i].position += particles[i].velocity * u_DeltaTime;
    }
)");
```

### Dispatching

```cpp
compute.SetUniform<float>("u_DeltaTime", dt);
compute.SetUniform<unsigned int>("u_Count", count);

compute.DispatchThreads(count);                         // one thread per particle
gl::Barrier(gl::BarrierType::Storage);                  // make the writes visible
```

| Method | Description |
|---|---|
| `Dispatch(x, y = 1, z = 1)` | Launch exactly `x * y * z` **work groups** |
| `DispatchThreads(x, y = 1, z = 1)` | Launch enough work groups to cover `x * y * z` **threads**, rounding up by the shader's `local_size`. This is the one you usually want. |
| `Vector3u GetLocalSize() const` | The `local_size` read from the shader |

Because `DispatchThreads` rounds up, the last group can contain extra threads. Always bounds-check `gl_GlobalInvocationID` in the shader, as the example does.

Other members: `ComputeShader()`, `explicit ComputeShader(std::string_view source)`, `bool LoadFromSource(source)` and `bool LoadFromFile(path)` (both `[[nodiscard]]`, same error reporting as [Shader](shader.md#errors-and-reloading)), `Use()`, `SetUniform<T>(name, args...)` (same types as `Shader`, including a camera: `SetUniform("u_Camera", camera)`), `GetId()`.

`Dispatch` and `SetUniform` bind the program themselves.

## Memory barriers

After a compute shader writes to a buffer or image, the GPU may not have finished or flushed the writes when the next command runs. Insert a barrier that names how the data will be used next:

```cpp
gl::Barrier(gl::BarrierType::Storage);
gl::Barrier(gl::BarrierType::Storage | gl::BarrierType::VertexAttributes);   // combine with |
```

| `gl::BarrierType` | Use it before... |
|---|---|
| `Storage` | another shader reads or writes an SSBO |
| `VertexAttributes` | drawing with the buffer as vertex data (`VertexArray::Draw(ssbo)`) |
| `Image` | accessing a `GpuTexture` image again |
| `TextureFetch` | sampling a texture the compute shader wrote |
| `BufferUpdate` | reading the buffer on the CPU (`Download` also does this itself) |
| `All` | anything (simplest, slowest) |

## Putting it together: GPU particles

A compute shader moves particles, and the same buffer is drawn as points. See the full code in [Recipes](recipes.md#gpu-particles).

Flow each frame:

```text
compute.SetUniform(...) -> compute.DispatchThreads(count)
Barrier(Storage | VertexAttributes)
shader.Use() -> SetUniform("u_Camera", ...) -> layout.Draw(buffer)
```
