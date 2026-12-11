// GLIM - Empty window
// The smallest useful program: opens a window, handles events, shows FPS in the title.

#include "GLIM/Graphics.hpp"

int main() {
    // The window owns the OpenGL context. Create it first so it is destroyed last.
    gl::Window window(1280, 720, "GLIM - Empty Window", gl::Mode::Mode2D);

    gl::Profiler profiler(0.5f); // refresh the FPS number every half second

    while (window.IsOpen()) {
        // 1. handle events (window handles close event itself)
        while (const std::optional<gl::Event> event = window.PollEvents()) {
            if (const auto* key = event->getIf<gl::Event::KeyPressed>()) {
                if (key->Scancode == gl::Keyboard::Scancode::Escape) {
                    window.Close();
                }
            }
        }

        // 2. update
        if (profiler.Tick()) {
            window.SetMetadata("FPS: " + std::to_string(profiler.GetAverageFPS()));
        }

        // 3. draw
        window.Clear(gl::Color(0.08f, 0.09f, 0.12f));

        // ... your drawing goes here ...

        window.Display();
    }
}
