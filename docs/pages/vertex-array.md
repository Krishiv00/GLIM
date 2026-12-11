# VertexArray

`gl::VertexArray` holds vertex data on the CPU side, uploads it for you and draws it. You describe *what one vertex looks like* once, then append vertices.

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

Internally this creates the VAO and VBO, computes the stride and offsets, sets up the attribute pointers, and re-uploads when the data changed.

## The three steps

### 1. Describe the layout

```cpp
template<typename T> void PushLayout(unsigned int count, bool normalized = false);
```

Each call adds one **attribute** of `count` components of type `T`. The first call is `location = 0` in the vertex shader, the second `location = 1`, and so on. Do this before the first `Append`.

| `T` | Shader input | Notes |
|---|---|---|
| `float` | `float`, `vec2`, `vec3`, `vec4` | The usual choice |
| `unsigned int` | `uint`, `uvec2`, `uvec3`, `uvec4` | Arrives as an **integer** |
| `unsigned char` | `uint`, `uvec2`, `uvec3`, `uvec4` | Arrives as an **integer** (0 to 255) |

Only these three types are supported.

`normalized` only matters for `unsigned int` and `unsigned char`:

| `normalized` | Shader input |
|---|---|
| `false` (default) | integer: `in uvec4 a_Color;` holds `0..255` |
| `true` | float in `0..1`: `in vec4 a_Color;` |

```cpp
va.PushLayout<unsigned char>(4, true);   // 4 bytes, read as vec4 in 0..1
```

### 2. Append vertices

```cpp
template<typename... Args> void Append(Args... args);
```

`Append` copies the raw bytes of every argument, in order, to the end of the buffer. The arguments just have to add up to whole vertices, so all of these are equivalent:

```cpp
va.Append(1.f, 2.f, 3.f,  0.f, 1.f, 0.f);                  // loose floats
va.Append(position, 0.f, 1.f, 0.f);                        // a Vector3f then three floats
va.Append(position, gl::Color(0.f, 1.f, 0.f));             // Vector3f then a Color (4 floats)
```

Any trivially copyable type works (`float`, `gl::Vector2f`, `gl::Vector3f`, `gl::Color`, `glm::vec3`, your own plain structs).

> [!WARNING]
> The **type** you pass decides how many bytes are written, and nothing checks it against your layout. A layout of `float` attributes needs `float` arguments:
>
> - `va.Append(1, 0, 0)` writes three 4-byte **ints**, which the GPU reads as garbage floats. Write `1.f, 0.f, 0.f`.
> - `va.Append(1.0, 0.0)` writes 8-byte **doubles**. Use the `f` suffix.
>
> The total number of bytes must be a multiple of the vertex size or an `assert` fires on upload (debug builds).

### 3. Draw

```cpp
shader.Use();
va.Draw();
```

`Draw()` uploads the data to the GPU first if anything changed since the last upload, then draws all vertices. The data is uploaded once and reused, so static meshes cost nothing per frame.

Drawing a `VertexArray` that has no layout asserts in debug builds and draws nothing in release builds.

## Primitive types

```cpp
gl::VertexArray va(gl::PrimitiveType::Lines);
va.SetPrimitiveType(gl::PrimitiveType::LineStrip);   // can be changed later
```

| `gl::PrimitiveType` | Every vertex... |
|---|---|
| `Points` | is one point. Set `gl_PointSize` in the vertex shader (point size control is enabled). |
| `Lines` | pairs up: 2 vertices per line segment |
| `LineStrip` | connects to the previous one |
| `Triangles` | groups of 3 form a triangle |
| `TriangleStrip` | forms a triangle with the previous two |
| `TriangleFan` | forms a triangle with the first vertex and the previous one |

`VertexArray()` with no argument is also allowed (it defaults to `Triangles`); `VertexArray(PrimitiveType)` is the usual constructor.

## Changing data

```cpp
va.Clear();          // removes all vertices, keeps the layout
va.Append(...);      // add new ones, uploaded on the next Draw()
```

Per-frame rebuilding is fine for a few thousand vertices (sprites, debug lines). Each change re-uploads the whole buffer, so for very large dynamic meshes do the work on the GPU or use [raw OpenGL](raw-opengl.md) with `glBufferSubData`.

| Member | Description |
|---|---|
| `void Clear()` | Remove all vertices and indices (layouts are kept) |
| `void ClearIndices()` / `void ClearInstances()` | Remove only the indices / the instance data |
| `unsigned int GetVertexCount() const` | Number of vertices appended |
| `unsigned int GetIndexCount() const` / `GetInstanceCount() const` | Number of indices / instances appended |
| `void Upload() const` | Force an upload now. `Draw()` does it automatically when needed. |
| `void SetPrimitiveType(PrimitiveType)` | Change how vertices are assembled |

## Drawing without CPU data

### `DrawEmpty(vertexCount)`

Draws `vertexCount` vertices with **no attributes at all**. The vertex shader builds everything from `gl_VertexID`. It is how you draw a full-screen pass without a buffer:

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

Draws vertices that live in a [shader storage buffer](ssbo-compute.md) (for example, written by a compute shader), reading them with this array's layout. The vertex count is the buffer size divided by the vertex size. See the GPU particles recipe in [Recipes](recipes.md#gpu-particles).

```cpp
particleLayout.Draw(particleBuffer);
```

After a `Draw(ssbo)` the array re-applies its own buffer on the next normal `Draw()`, so you can mix both on one object. Indices are not used by `Draw(ssbo)`.

## Common recipes

**Textured quad** (two triangles; position + texture coordinates):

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

(UV `(0, 0)` is the bottom-left of the image, and 2D screen y grows downwards, hence `v = 1` at the top edge.)

**A grid of lines:**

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

With indices, vertices are drawn in the order of the indices, so a shared corner is stored once:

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

`AppendIndices` takes any integer type (stored as `unsigned int`). Once there is at least one index, `Draw()` uses them. `ClearIndices()` goes back to drawing the vertices in order, and `Clear()` removes the vertices and the indices.

## Instancing

Instancing draws the same mesh many times in one call. There are two ways to give each instance its own data.

**Instance attributes.** Attributes that advance once per instance instead of once per vertex. Push the vertex layout first, then the instance layout, then append the data:

```cpp
gl::VertexArray mesh(gl::PrimitiveType::Triangles);
mesh.PushLayout<float>(2);            // location 0: vertex position
mesh.PushInstanceLayout<float>(2);    // location 1: per-instance offset
mesh.PushInstanceLayout<float>(3);    // location 2: per-instance color

mesh.Append(0.f, 0.1f,  -0.1f, -0.1f,  0.1f, -0.1f);

mesh.AppendInstance(-0.5f, 0.f,  1.f, 0.f, 0.f);   // instance 0
mesh.AppendInstance( 0.5f, 0.f,  0.f, 0.f, 1.f);   // instance 1

mesh.DrawInstanced();                 // draws GetInstanceCount() instances
```

```glsl
layout(location = 0) in vec2 a_Position;
layout(location = 1) in vec2 a_Offset;     // changes per instance
layout(location = 2) in vec3 a_Color;      // changes per instance
```

Instance attributes use the locations right after the vertex attributes. `PushLayout` can't be called after `PushInstanceLayout`.

**`gl_InstanceID`.** `DrawInstanced(count)` draws `count` instances with no instance attributes, and the vertex shader reads its data with `gl_InstanceID`, for example from an [SSBO](ssbo-compute.md):

```cpp
mesh.DrawInstanced(10000);
```

`Draw()` draws a single instance. `DrawEmpty(vertexCount, instanceCount)` combines `gl_VertexID` and `gl_InstanceID` with no buffers at all.

## Member reference

| Member | Description |
|---|---|
| `VertexArray()` / `VertexArray(PrimitiveType)` | Create |
| `void PushLayout<T>(count, normalized = false)` | Add a vertex attribute |
| `void PushInstanceLayout<T>(count, normalized = false)` | Add a per-instance attribute |
| `void Append(args...)` | Append raw vertex data |
| `void AppendInstance(args...)` | Append raw instance data |
| `void AppendIndices(indices...)` | Append indices |
| `void SetPrimitiveType(PrimitiveType)` | |
| `void Clear()` | |
| `void Upload() const` | |
| `void Draw() const` | Upload if needed, then draw |
| `void Draw(const SSBO&) const` | Draw vertices stored in an SSBO |
| `void DrawInstanced() const` / `DrawInstanced(unsigned int count) const` | Draw all instances / `count` instances |
| `void DrawEmpty(unsigned int count, unsigned int instances = 1) const` | Draw `count` attribute-less vertices |
| `unsigned int GetVertexCount() const` | |

`VertexArray` is move-only.
