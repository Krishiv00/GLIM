#pragma once

#include <deque>
#include <optional>
#include <string>
#include <utility>

#include "GL/glew.h"
#include "GLFW/glfw3.h"

#include "GLIM/Graphics/Color.hpp"
#include "GLIM/Graphics/VideoMode.hpp"
#include "GLIM/System/Event.hpp"

#include "GLIM/System/Vector2.hpp"
#include "GLIM/System/Clock.hpp"

namespace gl {
    enum class Style {
        Default, Close
    };

    enum class State {
        Windowed, Fullscreen
    };

    enum class Mode {
        Mode2D, Mode3D
    };

    class Window final {
    private:
        void pushEvent(Event event);

        void registerEventCallbacks();

        void applyCursorMode();

        GLFWwindow* m_Handle{nullptr};

        // state
        bool m_Fullscreen{false};
        bool m_Vsync{false};
        bool m_KeyRepeatEnabled{true};
        bool m_CaptureCloseEvent{false};
        bool m_MouseVisible{true};
        bool m_MouseCaptured{false};

        // before fullscreen toggled
        Vector2u m_LastSize;
        Vector2i m_LastPosition;

        std::deque<Event> m_EventQueue;

        float m_TargetFrameTime{0.f};

        Clock m_FrameClock;

    public:
        Window(
            unsigned int width, unsigned int height, const char* title, Mode mode,
            Style style = Style::Default, State state = State::Windowed
        );

        ~Window();

        Window() = default;
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        Window(Window&& other) noexcept;
        Window& operator=(Window&& other) noexcept;

        void Create(
            unsigned int width, unsigned int height, const char* title, Mode mode,
            Style style = Style::Default, State state = State::Windowed
        );

        void SetAspect(unsigned int num, unsigned int denom);

        void SetLimits(gl::Vector2u minSize, gl::Vector2u maxSize);

        void SetSize(Vector2u size);

        void SetPosition(Vector2i position);

        void SetMetadata(const std::string& string);

        void SetTitle(const std::string& title);

        void SetMouseVisible(bool visible);

        void SetMouseCaptured(bool captured);

        [[nodiscard]]
        bool IsMouseCaptured() const;

        void SetOpacity(float opacity);

        void SetAlwaysOnTop(bool alwaysOnTop);

        void SetBorderless(bool borderless);

        void RequestAttention();

        void SetFramerateLimit(unsigned int fps);

        void SetVsync(bool vsync);

        void SetKeyRepeatEnabled(bool state);

        void CaptureCloseEvent(bool capture);

        void SetFullscreen(bool fullscreen);

        void ToggleFullscreen();

        void Maximize();

        void Minimize();

        void Restore();

        [[nodiscard]]
        std::optional<Event> PollEvents();

        void Clear(Color clearColor = Color::Black, bool clearDf = true);

        void Display();

        void Close();

        [[nodiscard]]
        Vector2u GetSize() const;

        [[nodiscard]]
        float GetAspect() const;

        [[nodiscard]]
        Vector2u GetFramebufferSize() const;

        [[nodiscard]]
        Vector2i GetPosition() const;

        [[nodiscard]]
        bool IsOpen() const;

        [[nodiscard]]
        inline bool GetVsync() const noexcept {
            return m_Vsync;
        }

        [[nodiscard]]
        inline bool GetFullscreen() const noexcept {
            return m_Fullscreen;
        }

        operator GLFWwindow* () const {
            return m_Handle;
        }
    };
}
