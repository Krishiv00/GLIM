# Vectors, angles and colors

The `Vector2` and `Vector3` types (`Vector2f`, `Vector3i`, and so on) with their operations, plus the `gl::Angle` and `gl::Color` types.

```cpp
#include "GLIM/System.hpp"   // includes System/Vector2.hpp, Vector3.hpp, Angle.hpp and Color.hpp
```

## Vector2 and Vector3

`gl::Vector2<T>` and `gl::Vector3<T>` are small templated structs with public `x`, `y` (and `z`) members, initialised to zero.

| Alias | Type |
|---|---|
| `Vector2f`, `Vector3f` | `float` |
| `Vector2i`, `Vector3i` | `int` |
| `Vector2u`, `Vector3u` | `unsigned int` |

```cpp
gl::Vector2f a(1.f, 2.f);
gl::Vector3f p;                       // (0, 0, 0)
gl::Vector2u size = window.GetSize();
gl::Vector2f sizeF(size);             // convert between element types
```

Converting between element types (`Vector2u` to `Vector2f`, etc.) uses a converting constructor and is implicit where C++ allows it.

### Operators

| Expression | Result |
|---|---|
| `a + b`, `a - b`, `-a` | Component-wise |
| `a += b`, `a -= b` | In place |
| `a * s`, `s * a`, `a *= s` | Scale by a scalar of the same type |
| `a / s`, `a /= s` | Divide by a scalar |
| `a / b`, `a /= b` | Component-wise division by another vector |
| `a == b`, `a != b` | Exact comparison |

Division by zero is caught by an `assert` in debug builds.

### Methods

| Method | Vector2 | Vector3 |
|---|---|---|
| `Dot(b)` | scalar | scalar |
| `Cross(b)` | scalar (the z of the 3D cross product) | `Vector3` |
| `LengthSquared()` | scalar, no square root | same |
| `Length()` | scalar | same |
| `Normalize()` | unit vector pointing the same way | same |

```cpp
gl::Vector3f dir = (target - position).Normalize();
float distance = (target - position).Length();
float facing = forward.Dot(toEnemy);           // > 0: in front, < 0: behind
gl::Vector3f up  = right.Cross(forward);
```

> [!WARNING]
> `Normalize()` **returns a new vector** (it does not change `*this`), and it asserts if the length is zero. Guard it:
>
> ```cpp
> if (move.LengthSquared() > 0.f) move = move.Normalize();
> ```
>
> Prefer `LengthSquared()` for distance comparisons: `(a - b).LengthSquared() < r * r` avoids the square root.

> [!NOTE]
> Be careful with `Vector2u` / `Vector3u`: subtracting a larger value from a smaller one wraps around, because they are unsigned.

### Using vectors with shaders and GLM

Vectors are plain structs of floats, so they can go straight into a [VertexArray](vertex-array.md) and into `SetUniform`:

```cpp
vertices.Append(position, color.r, color.g, color.b);        // Vector3f is 3 floats in memory
shader.SetUniform<gl::Vector3f>("u_LightPos", lightPos);
```

GLIM vectors do not convert to GLM types automatically. Convert by hand when you need GLM matrix math:

```cpp
glm::vec3 g(v.x, v.y, v.z);
glm::mat4 model = glm::translate(glm::mat4(1.f), g);
```

There is no `Vector4`. Use `glm::vec4` or four floats.

## Angles

Everything in GLIM that takes or returns an angle uses `gl::Angle`, so the unit is always written where the value is created. It comes with `GLIM/System.hpp` (or `GLIM/System/Angle.hpp`) and works like `sf::Angle`.

```cpp
using namespace gl::Literals;

gl::Angle a = gl::Degrees(90.f);
gl::Angle b = gl::Radians(1.5708f);
gl::Angle c = 45_deg;                  // or 0.5_rad

float deg = a.AsDegrees();             // 90
float rad = a.AsRadians();             // for std::sin, GLM and shader uniforms
```

A plain `float` does not convert to an angle, so `camera.SetFov(60.f)` is a compile error. Write `camera.SetFov(gl::Degrees(60.f))`.

| Member | Description |
|---|---|
| `Angle()` | Zero |
| `float AsDegrees()` / `AsRadians()` | The value in that unit |
| `Angle WrapSigned()` | The same direction in `[-180°, 180°)` |
| `Angle WrapUnsigned()` | The same direction in `[0°, 360°)` |
| `+`, `-`, unary `-`, `+=`, `-=` | Between angles |
| `*`, `/`, `*=`, `/=` | Scale by a `float` |
| `angle / angle` | Their ratio, a `float` |
| `==`, `!=`, `<`, `<=`, `>`, `>=` | Compare. `0°` and `360°` are not equal |

GLM functions don't know about `gl::Angle`, so pass them radians:

```cpp
model = glm::rotate(model, angle.AsRadians(), glm::vec3(0.f, 1.f, 0.f));
```

## Color

`gl::Color` is four `float` channels from `0` to `1`.

```cpp
gl::Color orange(1.f, 0.5f, 0.f);           // alpha defaults to 1
gl::Color glass(0.2f, 0.4f, 1.f, 0.5f);     // with alpha
gl::Color white;                            // default-constructed = white (1, 1, 1, 1)
```

| Member | Description |
|---|---|
| `r`, `g`, `b`, `a` | The channels |
| `Color::Black`, `White`, `Red`, `Green`, `Blue`, `Yellow`, `Magenta`, `Cyan` | Opaque presets |
| `Color::Transparent` | `(0, 0, 0, 0)` |

Colors are used for `window.Clear(color)`. To pass one to a shader as a `vec4`, send the four channels:

```cpp
shader.SetUniform<float>("u_Tint", c.r, c.g, c.b, c.a);
```

or append them to a vertex: `vertices.Append(c)` writes all four floats (`gl::Color` is trivially copyable), matching a `PushLayout<float>(4)` attribute.

To use 0-255 values, divide by `255.f`: `gl::Color(255 / 255.f, 128 / 255.f, 0.f)`.
