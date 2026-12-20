# 3D models

`gl::Model` loads and parses a 3D model file into meshes and materials. The data stays on the CPU: you upload it to a [VertexArray](vertex-array.md) and draw it with your own [shader](shader.md).

```cpp
#include "GLIM/Graphics.hpp"   // or "GLIM/Graphics/Model.hpp"

gl::Model model;
if (!model.LoadFromFile("assets/ship.obj")) {
    // reason is on std::cerr
}
```

The only supported format is **Wavefront OBJ** (`.obj`, with `.mtl` materials). The extension check ignores case.

## Loading

`LoadFromFile` returns `false` and prints `[MODEL ERROR]` if the format is unsupported, the file can't be opened or it has no usable faces. A failed load leaves the object as it was.

A missing `.mtl` file or an invalid face only prints `[MODEL WARNING]`. The rest of the model still loads.

```cpp
if (gl::Model::IsSupported(path)) { /* checks the extension only */ }
```

## What you get

A model holds a list of meshes and a list of materials. Each mesh is an indexed **triangle list**.

| Type | Field | Meaning |
|---|---|---|
| `Model::Vertex` | `Vector3f Position` | |
| | `Vector3f Normal` | From the file, or generated |
| | `Vector2f TexCoord` | `(0, 0)` if the file has none |
| `Model::Mesh` | `std::string Name` | The group name (`g`), otherwise the object name (`o`) |
| | `std::vector<Vertex> Vertices` | |
| | `std::vector<std::uint32_t> Indices` | Three per triangle, into this mesh's `Vertices` |
| | `int MaterialIndex` | Index into `GetMaterials()`, `-1` if none |

A new mesh starts at each `o`, `g` or `usemtl` line that is followed by faces, so one object can produce several meshes. A `g` name stays in effect until the next `g` line, even past an `o` line.

## Members

| Member | Description |
|---|---|
| `bool LoadFromFile(path)` | `[[nodiscard]]`. Replaces the current contents on success |
| `static bool IsSupported(path)` | Whether the extension has a loader |
| `const std::vector<Mesh>& GetMeshes() const` | |
| `const std::vector<Material>& GetMaterials() const` | |
| `const Material* GetMaterial(const Mesh&) const` | The mesh's material, or `nullptr` |
| `bool GetBounds(Vector3f& min, Vector3f& max) const` | Axis-aligned bounding box. `false` if nothing is loaded |
| `std::size_t GetTriangleCount() const` | Across all meshes |
| `const std::string& GetName() const` | The file name without its extension |

## Parsing rules

### Geometry

- Read: `v`, `vt`, `vn`, `f`, `o`, `g`, `s`, `mtllib` and `usemtl`. Other statements, such as lines and curves, are ignored.
- Only `x y z` is read from `v`. Vertex colors are ignored.
- Faces can have any number of corners, including concave polygons. They are triangulated.
- Negative (relative) indices, `#` comments and `\` line continuations work.
- A face with a bad index or fewer than three corners is skipped.

### Normals

Normals in the file are used as they are. Where a face has none, they are generated:

| Smoothing group | Result |
|---|---|
| `s off`, `s 0` or no `s` line | Flat: one normal per face |
| `s 1`, `s 2`, ... | Smooth: averaged between faces of the same group, weighted by corner angle |

## Materials

| Field | MTL statement | Default |
|---|---|---|
| `Name` | `newmtl` | |
| `Ambient`, `Diffuse`, `Specular`, `Emission` | `Ka`, `Kd`, `Ks`, `Ke` | `(0, 0, 0)` |
| `Shininess` | `Ns` | `0` |
| `Opacity` | `d` or `Tr` (stored as `1 - Tr`) | `1` |
| `IndexOfRefraction` | `Ni` | `1` |
| `Illumination` | `illum` | empty `std::optional` |
| `Roughness`, `Metallic` | `Pr`, `Pm` | empty `std::optional` |

Texture maps are stored as `std::filesystem::path`, empty if the material doesn't have one:

| Field | MTL statement |
|---|---|
| `AmbientMap`, `DiffuseMap`, `SpecularMap` | `map_Ka`, `map_Kd`, `map_Ks` |
| `ShininessMap`, `EmissionMap`, `OpacityMap` | `map_Ns`, `map_Ke`, `map_d` |
| `BumpMap` | `map_Bump` or `bump` |
| `NormalMap` | `norm` |
| `RoughnessMap`, `MetallicMap` | `map_Pr`, `map_Pm` |

Paths are resolved against the `.mtl` file's folder. If the file is not there (absolute paths from another machine, different letter case, another image extension), the loader searches the folder tree below it. A map that can't be found is empty and `[MODEL WARNING]` is printed, so any non-empty map path points to a file that exists. Map options such as `-s` or `-bm` are skipped, not stored.

> [!NOTE]
> Texture images are **not** loaded for you. Load the ones you need into [`gl::Texture`](textures.md) objects. Both OBJ coordinates and GLIM textures put `(0, 0)` at the bottom-left, so no flipping is needed.

## Drawing a model

A complete viewer with diffuse textures, simple lighting and a camera placed to fit the model:

```cpp
#include <cmath>
#include <optional>
#include <vector>

#include "GLIM/Graphics.hpp"

int main() {
    gl::Window window(1280, 720, "Model viewer", gl::Mode::Mode3D);

    gl::Model model;
    if (!model.LoadFromFile("assets/ship.obj")) return 1;

    gl::Shader shader(
        R"(
            #version 460 core

            layout(location = 0) in vec3 a_Position;
            layout(location = 1) in vec3 a_Normal;
            layout(location = 2) in vec2 a_UV;

            uniform mat4 u_Camera;

            out vec3 v_Normal;
            out vec2 v_UV;

            void main() {
                v_Normal = a_Normal;
                v_UV = a_UV;
                gl_Position = u_Camera * vec4(a_Position, 1.0);
            }
        )",

        R"(
            #version 460 core

            in vec3 v_Normal;
            in vec2 v_UV;

            uniform vec3 u_Color;
            uniform sampler2D u_Texture;
            uniform int u_UseTexture;

            out vec4 FragColor;

            void main() {
                float light = 0.3 + 0.7 * max(dot(normalize(v_Normal), normalize(vec3(0.4, 1.0, 0.6))), 0.0);
                vec3 color = u_UseTexture != 0 ? texture(u_Texture, v_UV).rgb : u_Color;
                FragColor = vec4(color * light, 1.0);
            }
        )"
    );

    // one VertexArray per mesh
    std::vector<gl::VertexArray> meshes;

    for (const gl::Model::Mesh& mesh : model.GetMeshes()) {
        gl::VertexArray& va = meshes.emplace_back(gl::PrimitiveType::Triangles);
        va.PushLayout<float>(3);   // position
        va.PushLayout<float>(3);   // normal
        va.PushLayout<float>(2);   // uv

        for (const gl::Model::Vertex& vertex : mesh.Vertices) va.Append(vertex);
        for (const auto index : mesh.Indices) va.AppendIndices(index);
    }

    // one optional texture per material
    std::vector<std::optional<gl::Texture>> textures;

    for (const gl::Model::Material& material : model.GetMaterials()) {
        std::optional<gl::Texture>& slot = textures.emplace_back();
        if (material.DiffuseMap.empty()) continue;

        gl::Texture texture(0);
        if (texture.LoadFromFile(material.DiffuseMap)) slot = std::move(texture);
    }

    // place the camera so the whole model is visible
    gl::Vector3f min, max;
    model.GetBounds(min, max);

    const gl::Vector3f center = (min + max) * 0.5f;
    const float radius = (max - min).Length() * 0.5f;

    gl::Camera3D camera;
    camera.SetAspect(window.GetAspect());

    const float distance = radius / std::sin(camera.GetFov().AsRadians() / 2.f);
    camera.SetPosition(center + gl::Vector3f(0.f, 0.f, distance));
    camera.LookAt(center);
    camera.SetClipping(distance * 0.01f, distance + radius * 2.f);

    shader.SetUniform<int>("u_Texture", 0);

    while (window.IsOpen()) {
        while (const auto event = window.PollEvents()) { /* handle events */ }

        window.Clear(gl::Color(0.1f, 0.1f, 0.15f));

        shader.Use();
        shader.SetUniform("u_Camera", camera);

        for (std::size_t i = 0; i < meshes.size(); ++i) {
            const gl::Model::Mesh& mesh = model.GetMeshes()[i];
            const gl::Model::Material* material = model.GetMaterial(mesh);
            const bool textured = material && textures[mesh.MaterialIndex];

            const gl::Vector3f color = material ? material->Diffuse : gl::Vector3f(0.8f, 0.8f, 0.8f);

            shader.SetUniform<glm::vec3>("u_Color", glm::vec3(color.x, color.y, color.z));
            shader.SetUniform<int>("u_UseTexture", textured ? 1 : 0);
            if (textured) textures[mesh.MaterialIndex]->Bind();

            meshes[i].Draw();
        }

        window.Display();
    }
}
```

`Mode3D` culls back faces. If parts of a model are missing, see [Troubleshooting](troubleshooting.md).
