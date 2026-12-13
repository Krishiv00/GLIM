# VertexArray

`gl::VertexArray` stores vertex data on the CPU, uploads it when it changed and draws it. Describe one vertex once, then append vertices.

```cpp
gl::VertexArray triangle(gl::PrimitiveType::Triangles);
triangle.PushLayout<float>(2);   // location 0: position (x, y)
triangle.PushLayout<float>(3);   // location 1: color (r, g, b)

triangle.Append(
    0.f,  0.5f,  1.f, 0.f, 0.f,
   -0.5f, -0.5f, 0.f, 1.f, 0.f,
    0.5f, -0.5f, 0.f, 0.f, 1.f
);

triangle.Draw();
```

It creates the VAO, VBO and EBO, computes stride and offsets, sets the attribute pointers and re-uploads when the data changed.

## Usage

### 1. Layout

```cpp
template<typename T> void PushLayout(unsigned int count, bool normalized = false);
```

Each call adds one attribute of `count` components of type `T`. First call is `location = 0`, second `location = 1`, and so on. Do this before the first `Append`.

| `T` | Shader input | Notes |
|---|---|---|
| `float` | `float`, `vec2`, `vec3`, `vec4` | The usual choice |
| `int`, `short`, `signed char` | `int`, `ivec2`, `ivec3`, `ivec4` | Arrives as an **integer** |
| `unsigned int`, `unsigned short`, `unsigned char` | `uint`, `uvec2`, `uvec3`, `uvec4` | Arrives as an **integer** (`unsigned char`: 0 to 255) |

No other types are supported (`double`, plain `char`, ...).

`normalized` only applies to the integer types and converts them to floats:

| `normalized` | Shader input |
|---|---|
| `false` (default) | integer: `in uvec4 a_Color;` holds `0..255` |
| `true` | float: `in vec4 a_Color;` holds `0..1` (signed types: `-1..1`) |

```cpp
va.PushLayout<unsigned char>(4, true);   // 4 bytes, read as vec4 in 0..1
```

### 2. Append vertices

```cpp
template<typename... Args> void Append(Args... args);
```

`Append` copies the raw bytes of every argument, in order, to the end of the buffer. The arguments only have to add up to whole vertices:

```cpp
va.Append(1.f, 2.f, 3.f,  0.f, 1.f, 0.f);                  // loose floats
va.Append(position, 0.f, 1.f, 0.f);                        // Vector3f, then three floats
va.Append(position, gl::Color(0.f, 1.f, 0.f));             // Vector3f, then a Color (4 floats)
```

Any trivially copyable type works (`float`, `gl::Vector2f`, `gl::Vector3f`, `gl::Color`, `glm::vec3`, your own plain structs).

> [!WARNING]
> The argument **type** decides how many bytes are written. Nothing checks it against the layout.
>
> - `va.Append(1, 0, 0)` writes 4-byte **ints**, read as garbage floats. Write `1.f, 0.f, 0.f`.
> - `va.Append(1.0, 0.0)` writes 8-byte **doubles**. Use the `f` suffix.
>
> If the byte total isn't a multiple of the vertex size, an `assert` fires on upload (debug builds).

### 3. Draw

```cpp
shader.Use();
va.Draw();
```

`Draw()` uploads first if anything changed since the last upload, then draws all vertices. Unchanged data costs no upload.

Drawing with no layout asserts in debug builds and draws nothing in release builds.

## Buffer usage

```cpp
va.SetUsage(gl::BufferUsage::Static);
```

| `gl::BufferUsage` | For |
|---|---|
| `Dynamic` (default) | Data that is rebuilt now and then |
| `Static` | Built once, drawn many times |
| `Stream` | Rebuilt every frame |

This is only a hint to the driver. Changing it reallocates the GPU buffers on the next upload.

## Primitive types

```cpp
gl::VertexArray va(gl::PrimitiveType::Lines);
va.SetPrimitiveType(gl::PrimitiveType::LineStrip);   // can be changed later
```

| `gl::PrimitiveType` | Every vertex... |
|---|---|
| `Points` | is one point. Set `gl_PointSize` in the vertex shader (point size control is enabled). |
| `Lines` | pairs up: 2 vertices per segment |
| `LineStrip` | connects to the previous one |
| `Triangles` | groups of 3 form a triangle |
| `TriangleStrip` | forms a triangle with the previous two |
| `TriangleFan` | forms a triangle with the first vertex and the previous one |

`VertexArray()` without an argument defaults to `Triangles`.

## Changing data

```cpp
va.Clear();          // removes all vertices and indices, keeps the layout
va.Append(...);      // uploaded on the next Draw()
```

Any change re-uploads the whole buffer. The GPU memory is only reallocated when the data outgrew it, otherwise it is overwritten in place. Rebuilding every frame is fine for a few thousand vertices (sprites, debug lines). For large dynamic meshes, generate on the GPU or use [raw OpenGL](raw-opengl.md).

## Drawing without CPU data

### `DrawEmpty(vertexCount)`

Draws `vertexCount` vertices with **no attributes**. The vertex shader builds everything from `gl_VertexID`, for example a full-screen pass:

```cpp
gl::VertexArray fullscreen(gl::PrimitiveType::Triangles);
fullscreen.DrawEmpty(3);
```

```glsl
// vertex shader: one oversized triangle covering the screen
out vec2 v_UV;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    v_UV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
```

### `Draw(const SSBO&)`

Draws vertices stored in a [shader storage buffer](ssbo-compute.md) (for example written by a compute shader), read with this array's layout. Vertex count = buffer size / vertex size. Indices are not used. See the GPU particles recipe in [Recipes](recipes.md#gpu-particles).

```cpp
particleLayout.Draw(particleBuffer);
```

The next normal `Draw()` re-applies the array's own buffer, so both can be mixed on one object.

## Examples

**Textured quad** (position + texture coordinates):

```cpp
gl::VertexArray quad(gl::PrimitiveType::Triangles);
quad.PushLayout<float>(2);   // position
quad.PushLayout<float>(2);   // uv

quad.Append(
    0.f,   0.f,   0.f, 1.f,
    100.f, 0.f,   1.f, 1.f,
    100.f, 100.f, 1.f, 0.f,

    0.f,   0.f,   0.f, 1.f,
    100.f, 100.f, 1.f, 0.f,
    0.f,   100.f, 0.f, 0.f
);
```

UV `(0, 0)` is the bottom-left of the image and 2D screen y grows downwards, hence `v = 1` at the top edge.

**Grid of lines:**

```cpp
gl::VertexArray grid(gl::PrimitiveType::Lines);
grid.PushLayout<float>(3);
for (int i = -10; i <= 10; ++i) {
    grid.Append(float(i), 0.f, -10.f,   float(i), 0.f, 10.f);
    grid.Append(-10.f, 0.f, float(i),   10.f, 0.f, float(i));
}
```

**Points:**

```cpp
gl::VertexArray stars(gl::PrimitiveType::Points);
stars.PushLayout<float>(2);
// vertex shader: gl_PointSize = 4.0;
```

## Index buffers

With indices, vertices are drawn in index order, so a shared corner is stored once:

```cpp
gl::VertexArray quad(gl::PrimitiveType::Triangles);
quad.PushLayout<float>(2);

quad.Append(
    -0.5f, -0.5f,
     0.5f, -0.5f,
     0.5f,  0.5f,
    -0.5f,  0.5f
);

quad.AppendIndices(0, 1, 2,  0, 2, 3);

quad.Draw();
```

`AppendIndices` takes any integer type (stored as `unsigned int`). Once there is at least one index, `Draw()` uses them. `ClearIndices()` goes back to drawing in vertex order.

## Instancing

Draw the same mesh many times in one call. Two ways to give each instance its own data.

**Instance attributes** advance once per instance instead of once per vertex. Push the vertex layout first, then the instance layout:

```cpp
gl::VertexArray mesh(gl::PrimitiveType::Triangles);
mesh.PushLayout<float>(2);            // location 0: vertex position
mesh.PushInstanceLayout<float>(2);    // location 1: per-instance offset
mesh.PushInstanceLayout<float>(3);    // location 2: per-instance color

mesh.Append(0.f, 0.1f,  -0.1f, -0.1f,  0.1f, -0.1f);

mesh.AppendInstance(-0.5f, 0.f,  1.f, 0.f, 0.f);   // instance 0
mesh.AppendInstance( 0.5f, 0.f,  0.f, 0.f, 1.f);   // instance 1

mesh.DrawInstanced();                 // GetInstanceCount() instances
```

```glsl
layout(location = 0) in vec2 a_Position;
layout(location = 1) in vec2 a_Offset;     // per instance
layout(location = 2) in vec3 a_Color;      // per instance
```

Instance attributes take the locations after the vertex attributes. `PushLayout` can't be called after `PushInstanceLayout`.

**`gl_InstanceID`.** `DrawInstanced(count)` draws `count` instances without instance attributes. The shader reads its data with `gl_InstanceID`, for example from an [SSBO](ssbo-compute.md):

```cpp
mesh.DrawInstanced(10000);
```

`Draw()` draws one instance. `DrawEmpty(vertexCount, instanceCount)` combines `gl_VertexID` and `gl_InstanceID` with no buffers.

## Member reference

| Member | Description |
|---|---|
| `VertexArray()` / `VertexArray(PrimitiveType)` | Create |
| `void PushLayout<T>(count, normalized = false)` | Add a vertex attribute |
| `void PushInstanceLayout<T>(count, normalized = false)` | Add a per-instance attribute |
| `void Append(args...)` | Append raw vertex data |
| `void AppendInstance(args...)` | Append raw instance data |
| `void AppendIndices(indices...)` | Append indices |
| `void SetPrimitiveType(PrimitiveType)` | Change how vertices are assembled |
| `void SetUsage(BufferUsage)` | Buffer usage hint, `Dynamic` by default |
| `void Clear()` | Remove all vertices and indices (layouts are kept) |
| `void ClearIndices()` / `void ClearInstances()` | Remove only the indices / the instance data |
| `void Upload() const` | Upload now. `Draw()` does it when needed. |
| `void Draw() const` | Upload if needed, then draw |
| `void Draw(const SSBO&) const` | Draw vertices stored in an SSBO |
| `void DrawInstanced() const` / `DrawInstanced(unsigned int count) const` | Draw all instances / `count` instances |
| `void DrawEmpty(unsigned int count, unsigned int instances = 1) const` | Draw `count` attribute-less vertices |
| `unsigned int GetVertexCount() const` | Vertices appended |
| `unsigned int GetIndexCount() const` / `GetInstanceCount() const` | Indices / instances appended |

`VertexArray` is move-only.
