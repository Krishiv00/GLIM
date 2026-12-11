# Cameras

A camera produces one `glm::mat4`, the **view-projection matrix**. `Camera2D` and `Camera3D` both derive from `gl::Camera`:

```cpp
glm::mat4 vp = camera.GetVP();                 // the raw matrix
shader.SetUniform("u_Camera", camera);         // upload it as a mat4 uniform
```

```glsl
uniform mat4 u_Camera;
// 2D:  gl_Position = u_Camera * vec4(a_Position, 0.0, 1.0);
// 3D:  gl_Position = u_Camera * u_Model * vec4(a_Position, 1.0);
```

Every setter updates the matrix immediately.

## Camera2D

An orthographic camera in **pixel units**: `(0, 0)` is the top-left of the view and y grows downwards.

```cpp
gl::Camera2D camera(gl::Vector2f(0.f, 0.f), gl::Vector2f(window.GetSize()));
```

| Parameter | Meaning |
|---|---|
| `position` | World coordinate shown at the **top-left** of the view when the zoom is `1` and the rotation is `0` |
| `size` | How much of the world is visible at zoom 1, normally the window size |

Zoom and rotation happen around the **centre** of the view, `position + size / 2`, so the point in the middle of the screen stays there when you zoom or rotate.

### Members

| Member | Description |
|---|---|
| `Camera2D()` | Position `(0,0)`, size `(1,1)`, zoom `1` |
| `Camera2D(position, size)` | |
| `void Move(Vector2f delta)` | Add to the position |
| `void Rotate(float delta)` | Add to the rotation (radians) |
| `void Zoom(float delta)` | **Add** to the zoom factor |
| `void SetPosition(Vector2f)` / `GetPosition()` | Top-left corner at zoom 1 and rotation 0 |
| `void SetCenter(Vector2f)` / `GetCenter()` | The world point in the middle of the view |
| `void SetSize(Vector2f)` / `GetSize()` | |
| `void SetRotation(float)` / `GetRotation()` | Radians |
| `void SetZoom(float)` / `GetZoom()` | `1` = normal, `2` = twice as big |

Zoom is clamped between `Camera2D::MinZoom` (`0.01`) and `Camera2D::MaxZoom` (`100`). The visible area is `size / zoom`.

## Camera3D

A perspective camera: a position, a yaw/pitch rotation and a field of view. There is no roll, the up direction is always world +Y.

```cpp
gl::Camera3D camera(gl::Vector3f(0.f, 1.6f, 4.f), gl::Vector2f(-1.5708f, 0.f));
camera.SetAspect(1280.f / 720.f);
camera.SetFov(70.f);
```

### Rotation

`rotation` is a `Vector2f`: `x` = **yaw**, `y` = **pitch**, in **radians**.

| Rotation | Direction |
|---|---|
| yaw `0` | toward **+X** |
| yaw `pi / 2` | toward **+Z** |
| yaw `-pi / 2` | toward **-Z** |
| pitch `> 0` | look up |
| pitch `< 0` | look down |

Pitch is clamped to ±89°. Yaw wraps around.

### Defaults

| Property | Default |
|---|---|
| Field of view | 60° |
| Aspect ratio | `1.0` |
| Near / far plane | `0.1` / `1000` |

> [!WARNING]
> The default aspect ratio is `1`. Call `SetAspect(width / height)` after creating the camera and again on every `Resized` event, or the picture is stretched.

### Members

| Member | Description |
|---|---|
| `Camera3D()` | Position `(0,0,0)`, rotation `(0,0)` |
| `Camera3D(Vector3f position, Vector2f rotation)` | |
| `void Move(Vector3f delta)` | Move in **world** space |
| `void Rotate(Vector2f delta)` | Add to yaw (`x`) and pitch (`y`), radians |
| `void SetPosition(Vector3f)` / `GetPosition()` | |
| `void SetRotation(Vector2f)` / `GetRotation()` | |
| `void LookAt(Vector3f target)` | Turn to face a point. Does nothing if the target is at the camera's position. |
| `void SetFov(float degrees)` | Vertical field of view in degrees |
| `void SetAspect(float aspect)` | width / height |
| `void SetClipping(float near, float far)` | Near and far plane distances |
| `Vector3f GetForward() const` | Unit vector the camera looks along (including pitch) |
| `Vector3f GetFront() const` | Forward flattened onto the ground (y = 0), normalized |
| `Vector3f GetRight() const` | Unit vector to the camera's right |
| `Vector3f GetUp() const` | Unit vector above the camera (tilts with pitch) |

### Mouse look

In `Mode3D` the cursor is hidden but not locked. `window.SetMouseCaptured(true)` locks it to the window so `MouseMoved::Delta` keeps reporting movement with no edges. The [3D boilerplate](bp-3d.md) instead centres the cursor every frame with `gl::Mouse::SetPosition`. Either way the camera rotates by `MouseMoved::Delta`:

```cpp
camera.Rotate(gl::Vector2f(
    static_cast<float>(moved->Delta.x) * sensitivity,
    static_cast<float>(-moved->Delta.y) * sensitivity
));
```

`SetPosition` also updates the reference point for `MouseMoved::Delta`, so recentering doesn't produce a delta.

### Model matrices

The camera provides view and projection only. Per-object transforms are built with GLM and sent as a uniform:

```cpp
glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(2.f, 0.f, -3.f));
shader.SetUniform<glm::mat4>("u_Model", model);
```
