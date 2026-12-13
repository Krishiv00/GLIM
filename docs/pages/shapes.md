# Shapes and collision

Simple 2D and 3D shapes with an `Intersects()` function for every pair that makes sense. They are plain data structs: nothing is drawn and they don't have to match what you render. Use them for collision, hit tests and picking.

```cpp
#include "GLIM/Graphics.hpp"   // includes System/Shapes.hpp
```

```cpp
gl::Circle  ball{{100.f, 200.f}, 32.f};
gl::Rectangle wall({0.f, 0.f}, {800.f, 20.f});

if (gl::Intersects(ball, wall)) { /* bounce */ }
```

`Intersects(a, b)` and `Intersects(b, a)` always agree and return a `bool`. Touching counts as intersecting (except the collinear case in [Accuracy notes](#accuracy-notes)).

## 2D shapes

| Struct | Fields | Meaning |
|---|---|---|
| `Rectangle` | `position`, `size` | `position` is the **top-left (minimum) corner**, `size` extends towards +x and +y. Axis-aligned. |
| `Circle` | `position`, `radius` | `position` is the **centre** |
| `Triangle` | `p0`, `p1`, `p2` | Three corners, any winding |
| `Polygon2D` | `vertices` (`std::vector<Vector2f>`) | Corners in order around the outline |
| `Line2D` | `p0`, `p1` | A segment |
| `Point2D` | `position` | A point |

```cpp
gl::Rectangle r(gl::Vector2f(10.f, 20.f), gl::Vector2f(100.f, 50.f));    // x 10..110, y 20..70
gl::Triangle t(gl::Vector2f(0, 0), gl::Vector2f(50, 0), gl::Vector2f(25, 40));
gl::Polygon2D poly({{0, 0}, {40, 0}, {40, 40}, {0, 40}});
```

## 3D shapes

| Struct | Fields | Meaning |
|---|---|---|
| `Cuboid` | `position`, `size` | `position` is the **minimum corner**, `size` extends towards +x, +y, +z. Axis-aligned. |
| `Sphere` | `position`, `radius` | `position` is the **centre** |
| `Cone` | `base`, `tip`, `radius` | `base` is the centre of the base disk, `tip` the apex, `radius` the base radius |
| `Cylinder` | `base`, `tip`, `radius` | The two ends of the axis, and the radius |
| `Polygon3D` | `vertices`, `normal` | A flat polygon and its plane normal |
| `Line3D` | `p0`, `p1` | A segment |
| `Point3D` | `position` | A point |

```cpp
gl::Cuboid box(gl::Vector3f(0, 0, 0), gl::Vector3f(2, 2, 2));
gl::Sphere ball(gl::Vector3f(1, 1, 1), 0.5f);
gl::Cone cone(gl::Vector3f(0, 0, 0), gl::Vector3f(0, 3, 0), 1.f);
```

## Which pairs exist

`Intersects` is declared for these combinations, in **both orders**:

| 2D | `Point2D` | `Circle` | `Rectangle` | `Triangle` | `Polygon2D` | `Line2D` |
|---|---|---|---|---|---|---|
| `Point2D` | yes | yes | yes | yes | yes | yes |
| `Circle` | | yes | yes | yes | yes | yes |
| `Rectangle` | | | yes | yes | yes | yes |
| `Triangle` | | | | yes | yes | yes |
| `Polygon2D` | | | | | yes | yes |
| `Line2D` | | | | | | yes |

| 3D | `Point3D` | `Sphere` | `Cuboid` | `Cone` | `Cylinder` | `Polygon3D` | `Line3D` |
|---|---|---|---|---|---|---|---|
| `Point3D` | yes | yes | yes | yes | yes | yes | yes |
| `Sphere` | | yes | yes | yes | yes | yes | yes |
| `Cuboid` | | | yes | yes | yes | yes | yes |
| `Cone` | | | | yes | yes | yes | yes |
| `Cylinder` | | | | | yes | yes | yes |
| `Polygon3D` | | | | | | yes | yes |
| `Line3D` | | | | | | | yes |

Mixing 2D and 3D shapes is not supported. A pair that doesn't exist is a compile error.

## Examples

**Mouse hover over a button:**

```cpp
gl::Rectangle button({100.f, 100.f}, {200.f, 60.f});
gl::Point2D mouse(gl::Vector2f(gl::Mouse::GetPosition(window)));
bool hovered = gl::Intersects(mouse, button);
```

(For a moved or zoomed `Camera2D`, convert the mouse to world coordinates first: [Keyboard and mouse](input.md#converting-to-world-coordinates-2d).)

**Player vs. wall list:**

```cpp
for (const gl::Rectangle& wall : walls) {
    if (gl::Intersects(playerBox, wall)) { /* resolve */ }
}
```

**Ray-ish check with a segment:**

```cpp
gl::Line3D bullet(muzzle, muzzle + direction * 50.f);
if (gl::Intersects(bullet, enemyBounds)) hit();
```

## Accuracy notes

Meant for game-style collision, not exact geometry.

- Rectangles and cuboids are axis-aligned. Use `Polygon2D` / `Polygon3D` for rotated boxes.
- **Cylinder is tested as a capsule** in its pairings with spheres, cylinders, lines and polygons: the axis is a segment with a radius, so the flat ends behave like rounded caps and near-miss results at the ends can be `true`.
- Cone pairings use a broad phase and an approximation.
- **Collinear 2D segments:** the 2D segment test returns `false` for overlapping segments on the same line. `Line2D` vs `Line2D` misses such an overlap, and shapes that only touch along a shared straight edge (with no corner inside the other shape) may not be reported. 3D lines are not affected.
- Point-vs-point and point-on-line use a small tolerance, so only (nearly) exact hits count.
- Polygons must be simple (non-self-intersecting). `Polygon3D` vertices must lie on one plane with the stored `normal`, which doesn't have to be unit length.

Test a pair with a known case first if you need exact results.
