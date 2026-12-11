# Coming from SFML

GLIM deliberately mirrors **SFML 3**, so most of your reflexes carry over. This page maps the SFML calls you know to their GLIM equivalents, and lists where the two genuinely differ.

## Quick translation

| SFML 3 | GLIM |
|---|---|
| `sf::RenderWindow window(sf::VideoMode({1280, 720}), "T")` | `gl::Window window(1280, 720, "T", gl::Mode::Mode2D)` |
| `window.IsOpen()` | `window.IsOpen()` |
| `window.pollEvent()` | `window.PollEvents()` |
| `event->getIf<sf::Event::KeyPressed>()` | `event->getIf<gl::Event::KeyPressed>()` |
| `event->is<sf::Event::Closed>()` | none, see [differences](#differences) |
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
while (window.IsOpen()) {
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
        // no Closed event needed
    }
    window.Clear();
    shader.Use();
    shader.SetUniform("u_Camera", camera);
    vertices.Draw();
    window.Display();
}
```

## Differences

**No `Closed` event.** The close button makes `IsOpen()` return `false` by itself.

**No `draw()` and no `Drawable`.** SFML draws objects with `window.draw(sprite)`. In GLIM you draw by binding a shader, setting uniforms and calling `Draw()` on a `VertexArray`. There are no built-in sprites, shapes or text. A sprite is a textured quad (see [Textures](textures.md)); a rectangle is 6 vertices. That's the price and the benefit: you control the shader and the vertex format completely.

**Colors are floats.** `gl::Color` uses `0.0` to `1.0`, not `0` to `255`.

**Time is a `float` of seconds.** There is no `sf::Time` type.

**The mode is explicit.** `gl::Window` takes `Mode2D` or `Mode3D` since it configures depth testing and culling. SFML has no equivalent because it is 2D-first.

**Audio needs a device object.** Create one `gl::AudioDevice` before any `Sound` or `Music`.

**Shaders are `Use()`d explicitly.** SFML binds a shader as part of `draw(..., &shader)`. In GLIM you call `shader.Use()` before drawing. `SetUniform` binds the shader itself, so uniforms always reach the right program.

**Cameras give a matrix.** `sf::View` is applied to a render target for you. `gl::Camera2D` and `gl::Camera3D` produce a matrix that *your shader* multiplies positions by.

**Window sizes and positions.** Positions in `Mouse::GetPosition` are in window pixels like SFML, but 2D world coordinates only match them when the `Camera2D` size equals the window size, position is `(0, 0)` and zoom is `1`.

**There is no `sf::RenderTexture` class.** Use [`RenderTarget`](render-target.md).

## What GLIM adds over SFML

- A real 3D mode with a ready-made first-person [`Camera3D`](cameras.md#camera3d).
- Programmable everything: your own vertex layouts, shaders, compute shaders, SSBOs.
- Direct access to OpenGL when you need it ([Using raw OpenGL](raw-opengl.md)): the main gap in SFML.
