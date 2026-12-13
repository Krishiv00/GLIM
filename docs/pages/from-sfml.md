# Coming from SFML

GLIM mirrors **SFML 3**. This page maps SFML calls to their GLIM equivalents and lists where the two differ.

## Quick translation

| SFML 3 | GLIM |
|---|---|
| `sf::RenderWindow window(sf::VideoMode({1280, 720}), "T")` | `gl::Window window(1280, 720, "T", gl::Mode::Mode2D)` |
| `window.isOpen()` | `window.IsOpen()` |
| `window.pollEvent()` | `window.PollEvents()` |
| `event->getIf<sf::Event::KeyPressed>()` | `event->GetIf<gl::Event::KeyPressed>()` |
| `event->is<sf::Event::Closed>()` | `event->Is<gl::Event::Closed>()`, only after `window.CaptureCloseEvent(true)`, see [differences](#differences) |
| `key->scancode` | `key->Scancode` |
| `resized->size` | `resized->Size` |
| `sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::W)` | `gl::Keyboard::IsKeyPressed(gl::Keyboard::Scancode::W)` |
| `sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)` | `gl::Mouse::IsButtonPressed(gl::Mouse::Button::Left)` |
| `sf::Mouse::getPosition(window)` | `gl::Mouse::GetPosition(window)` |
| `sf::Mouse::setPosition(pos, window)` | `gl::Mouse::SetPosition(window, pos)` (argument order differs) |
| `window.clear(sf::Color::Black)` | `window.Clear(gl::Color::Black)` |
| `window.display()` | `window.Display()` |
| `window.close()` | `window.Close()` |
| `window.setFramerateLimit(60)` | `window.SetFramerateLimit(60)` |
| `window.setVerticalSyncEnabled(true)` | `window.SetVsync(true)` |
| `window.setTitle("x")` | `window.SetTitle("x")` |
| `window.setMouseCursorVisible(false)` | `window.SetMouseVisible(false)` |
| `window.setKeyRepeatEnabled(false)` | `window.SetKeyRepeatEnabled(false)` |
| `window.getSize()` | `window.GetSize()` |
| `sf::Vector2f` / `sf::Vector2i` / `sf::Vector2u` | `gl::Vector2f` / `Vector2i` / `Vector2u` |
| `v.length()`, `v.normalized()`, `v.dot(w)` | `v.Length()`, `v.Normalize()`, `v.Dot(w)` |
| `sf::Clock::restart().asSeconds()` | `clock.Restart()` (already `float` seconds) |
| `clock.getElapsedTime().asSeconds()` | `clock.GetElapsedTime()` |
| `sf::Texture::loadFromFile(path)` | `gl::Texture::LoadFromFile(path)` |
| `sf::Shader::loadFromFile(...)` | `gl::Shader::LoadFromFile(vert, frag)`, or `gl::Shader(vertSource, fragSource)` / `LoadFromSource` for GLSL strings |
| `shader.setUniform("u", 1.f)` | `shader.SetUniform<float>("u", 1.f)` |
| `sf::View` | `gl::Camera2D` |
| `sf::Music`, `sf::Sound` | `gl::Music`, `gl::Sound` (plus a `gl::AudioDevice`) |
| `rect.findIntersection(other)` | `gl::Intersects(rect, other)` |
| `sf::Color(255, 128, 0)` | `gl::Color(1.f, 0.5f, 0.f)` |

A typical SFML loop becomes:

```cpp
// SFML 3
while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) window.close();
    }
    window.clear();
    window.draw(shape);
    window.display();
}
```

```cpp
// GLIM
while (window.IsOpen()) {
    while (const std::optional<gl::Event> event = window.PollEvents()) {
        // the close button is handled for you
    }
    window.Clear();
    shader.Use();
    shader.SetUniform("u_Camera", camera);
    vertices.Draw();
    window.Display();
}
```

## Differences

**The close button closes the window by itself.** `IsOpen()` turns `false` and no `Closed` event is sent. To get SFML's behaviour (event, then you call `Close()`), use `window.CaptureCloseEvent(true)`. See [Window](window.md#closing).

**No `draw()` and no `Drawable`.** You bind a shader, set uniforms and call `Draw()` on a `VertexArray`. No built-in sprites, shapes or text: a sprite is a textured quad (see [Textures](textures.md)), a rectangle is 6 vertices. You control the shader and vertex format fully.

**Colors are floats.** `gl::Color` uses `0.0` to `1.0`, not `0` to `255`.

**Time is a `float` of seconds.** There is no `sf::Time` type.

**The mode is explicit.** `gl::Window` takes `Mode2D` or `Mode3D`, which sets depth testing and culling.

**Audio needs a device object.** Create one `gl::AudioDevice` before any `Sound` or `Music`.

**Shaders are `Use()`d explicitly** before drawing. `SetUniform` binds the shader itself, so uniforms always reach the right program.

**Cameras give a matrix.** `Camera2D` / `Camera3D` produce a matrix that your shader multiplies positions by. Nothing is applied to the window for you.

**Mouse positions** are window pixels like SFML, but 2D world coordinates only match them when the `Camera2D` size equals the window size, position is `(0, 0)` and zoom is `1`.

**`sf::RenderTexture`** is [`RenderTarget`](render-target.md).

## What GLIM adds over SFML

- A 3D mode with a first-person [`Camera3D`](cameras.md#camera3d).
- Your own vertex layouts, shaders, compute shaders and SSBOs.
- Direct OpenGL access ([Using raw OpenGL](raw-opengl.md)).
