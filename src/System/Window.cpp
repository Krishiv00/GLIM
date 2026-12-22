#include <algorithm>
#include <cassert>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "GLIM/System/Window.hpp"
#include "GLIM/System/Input.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include "GLFW/glfw3native.h"
#endif

using namespace gl;

[[nodiscard]]
static constexpr bool ModAlt(int mods) noexcept {
    return (mods & GLFW_MOD_ALT) != 0;
}

[[nodiscard]]
static constexpr bool ModControl(int mods) noexcept {
    return (mods & GLFW_MOD_CONTROL) != 0;
}

[[nodiscard]]
static constexpr bool ModShift(int mods) noexcept {
    return (mods & GLFW_MOD_SHIFT) != 0;
}

[[nodiscard]]
static constexpr bool ModSuper(int mods) noexcept {
    return (mods & GLFW_MOD_SUPER) != 0;
}

static constexpr float FrameSleepMargin = 0.002f;

#ifdef _WIN32
constexpr UINT_PTR ModalTimerId = 0x474C;

static void* s_AppFiber = nullptr;
static void* s_PollFiber = nullptr;
static WNDPROC s_GlfwProc = nullptr;

static bool s_InModalLoop = false;
static bool s_Suspended = false;
static bool s_EndBatch = false;
static bool s_ShuttingDown = false;

static void CALLBACK PollFiberMain(void*) {
    for (;;) {
        glfwPollEvents();
        SwitchToFiber(s_AppFiber);
    }
}

static void Poll() {
    if (!s_PollFiber) {
        s_AppFiber = IsThreadAFiber()
            ? GetCurrentFiber() : ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH);

        if (s_AppFiber) {
            s_PollFiber = CreateFiberEx(0, 0, FIBER_FLAG_FLOAT_SWITCH, PollFiberMain, nullptr);
        }
    }

    if (!s_PollFiber) {
        glfwPollEvents();
        return;
    }

    s_Suspended = false;
    SwitchToFiber(s_PollFiber);
}

static LRESULT CALLBACK ResizeProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ENTERSIZEMOVE) {
        s_InModalLoop = true;
        SetTimer(hwnd, ModalTimerId, USER_TIMER_MINIMUM, nullptr);
    } else if (message == WM_EXITSIZEMOVE) {
        s_InModalLoop = false;
        KillTimer(hwnd, ModalTimerId);
    }

    const LRESULT result = CallWindowProcW(s_GlfwProc, hwnd, message, wParam, lParam);
    const bool frameDue = message == WM_SIZE || message == WM_MOVE || (message == WM_TIMER && wParam == ModalTimerId);

    if (
        frameDue && s_InModalLoop && !s_ShuttingDown &&
        s_PollFiber && GetCurrentFiber() == s_PollFiber
    ) {
        s_Suspended = true;
        SwitchToFiber(s_AppFiber);
    }

    return result;
}
#endif

static void InstallLiveResize(GLFWwindow* window) {
#ifdef _WIN32
    s_GlfwProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(
        glfwGetWin32Window(window), GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(ResizeProc)
    ));
#endif
}

static void PumpEvents() {
#ifdef _WIN32
    Poll();
    s_EndBatch = s_Suspended;
#else
    glfwPollEvents();
#endif
}

static bool TakeEndOfBatch() {
#ifdef _WIN32
    return std::exchange(s_EndBatch, false);
#else
    return false;
#endif
}

static void FinishPendingResize(GLFWwindow* window) {
#ifdef _WIN32
    if (!s_Suspended) return;

    s_ShuttingDown = true;
    SendMessageW(glfwGetWin32Window(window), WM_CANCELMODE, 0, 0);
    Poll();
    s_ShuttingDown = false;
    s_EndBatch = false;
#endif
}

void Window::pushEvent(Event event) {
    m_EventQueue.push_back(std::move(event));
}

void Window::registerEventCallbacks() {
    assert(m_Handle && "window not created yet");

    glfwSetWindowUserPointer(m_Handle, this);

    // resize
    glfwSetFramebufferSizeCallback(m_Handle, [](GLFWwindow* w, int width, int height) {
        glViewport(0, 0, width, height);

        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        Event resized = Event::Resized(Vector2u(
            static_cast<unsigned int>(width),
            static_cast<unsigned int>(height)
        ));

        // keep only the final size: overwrite the pending resize event if there is one
        const auto pending = std::find_if(
            self->m_EventQueue.begin(), self->m_EventQueue.end(),
            [](const Event& e) { return e.Is<Event::Resized>(); }
        );

        if (pending != self->m_EventQueue.end()) *pending = std::move(resized);
        else self->pushEvent(std::move(resized));
    });

    // close button, Alt+F4, ...
    glfwSetWindowCloseCallback(m_Handle, [](GLFWwindow* w) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        if (self->m_CaptureCloseEvent) {
            // cancel the close
            glfwSetWindowShouldClose(w, GLFW_FALSE);
            self->pushEvent(Event::Closed());
        }
    });

    // focus lost / gained
    glfwSetWindowFocusCallback(m_Handle, [](GLFWwindow* w, int focused) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        if (focused) self->pushEvent(Event::FocusGained());
        else self->pushEvent(Event::FocusLost());
    });

    // keyboard
    glfwSetKeyCallback(m_Handle, [](GLFWwindow* w, int key, int /*scancode*/, int action, int mods) {
        if (key < 0) return;

        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        if (action == GLFW_PRESS || (self->m_KeyRepeatEnabled && action == GLFW_REPEAT)) {
            if (key < Keyboard::KEY_COUNT) {
                Keyboard::s_States[key] = true;
            }

            self->pushEvent(Event::KeyPressed(
                static_cast<Keyboard::Scancode>(key),
                ModAlt(mods), ModControl(mods),
                ModShift(mods), ModSuper(mods)
            ));
        }

        else if (action == GLFW_RELEASE) {
            if (key < Keyboard::KEY_COUNT) Keyboard::s_States[key] = false;

            self->pushEvent(Event::KeyReleased(
                static_cast<Keyboard::Scancode>(key),
                ModAlt(mods), ModControl(mods),
                ModShift(mods), ModSuper(mods)
            ));
        }
    });

    // text / unicode input
    glfwSetCharCallback(m_Handle, [](GLFWwindow* w, unsigned int codepoint) {
        static_cast<Window*>(glfwGetWindowUserPointer(w))->pushEvent(Event::TextEntered(
            static_cast<char32_t>(codepoint)
        ));
    });

    // cursor movement
    glfwSetCursorPosCallback(m_Handle, [](GLFWwindow* w, double x, double y) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        const Vector2i curPos(static_cast<int>(x), static_cast<int>(y));
        const Vector2i delta = curPos - Mouse::s_LastPosition;

        self->pushEvent(Event::MouseMoved(curPos, delta));

        Mouse::s_LastPosition = curPos;
    });

    // cursor enter / leave
    glfwSetCursorEnterCallback(m_Handle, [](GLFWwindow* w, int entered) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        if (entered) self->pushEvent(Event::MouseEntered());
        else self->pushEvent(Event::MouseLeft());
    });

    // mouse buttons
    glfwSetMouseButtonCallback(m_Handle, [](GLFWwindow* w, int button, int action, int /*mods*/) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        if (button >= 0 && button < Mouse::BUTTON_COUNT) {
            Mouse::s_States[button] = action == GLFW_PRESS;
        }

        const Vector2i pos = Mouse::GetPosition(self->m_Handle);

        if (action == GLFW_PRESS) {
            self->pushEvent(Event::MouseButtonPressed(static_cast<Mouse::Button>(button), pos));
        } else if (action == GLFW_RELEASE) {
            self->pushEvent(Event::MouseButtonReleased(static_cast<Mouse::Button>(button), pos));
        }
    });

    // scroll wheel
    glfwSetScrollCallback(m_Handle, [](GLFWwindow* w, double xoffset, double yoffset) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        self->pushEvent(Event::MouseWheelScrolled(
            Vector2f(static_cast<float>(xoffset), static_cast<float>(yoffset)),
            Mouse::GetPosition(self->m_Handle)
        ));
    });

    // file dropped
    glfwSetDropCallback(m_Handle, [](GLFWwindow* w, int count, const char** paths) {
        Window* self = static_cast<Window*>(glfwGetWindowUserPointer(w));

        std::vector<std::filesystem::path> droppedFiles;
        droppedFiles.reserve(static_cast<std::size_t>(count));

        for (int i = 0; i < count; ++i) {
            droppedFiles.push_back(paths[i]);
        }

        self->pushEvent(Event::Dropped(std::move(droppedFiles)));
    });
}

Window::Window(
    unsigned int width, unsigned int height, const char* title, Mode mode,
    Style style, State state
) {
    Create(width, height, title, mode, style, state);
}

Window::~Window() {
    if (m_Handle) {
        FinishPendingResize(m_Handle);
        glfwDestroyWindow(m_Handle);
        glfwTerminate();
    }
}

Window::Window(Window&& other) noexcept
    : m_Handle(std::exchange(other.m_Handle, nullptr)),
    m_Fullscreen(other.m_Fullscreen), m_Vsync(other.m_Vsync), m_KeyRepeatEnabled(other.m_KeyRepeatEnabled),
    m_CaptureCloseEvent(other.m_CaptureCloseEvent),
    m_MouseVisible(other.m_MouseVisible), m_MouseCaptured(other.m_MouseCaptured),
    m_LastSize(other.m_LastSize), m_LastPosition(other.m_LastPosition),
    m_EventQueue(std::move(other.m_EventQueue)),
    m_TargetFrameTime(other.m_TargetFrameTime), m_FrameClock(other.m_FrameClock) {
    if (m_Handle) glfwSetWindowUserPointer(m_Handle, this);
}

Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        if (m_Handle) {
            FinishPendingResize(m_Handle);
            glfwDestroyWindow(m_Handle);
            if (!other.m_Handle) glfwTerminate();
        }

        m_Handle = std::exchange(other.m_Handle, nullptr);

        m_Fullscreen = other.m_Fullscreen;
        m_Vsync = other.m_Vsync;
        m_KeyRepeatEnabled = other.m_KeyRepeatEnabled;
        m_CaptureCloseEvent = other.m_CaptureCloseEvent;
        m_MouseVisible = other.m_MouseVisible;
        m_MouseCaptured = other.m_MouseCaptured;

        m_LastSize = other.m_LastSize;
        m_LastPosition = other.m_LastPosition;

        m_EventQueue = std::move(other.m_EventQueue);

        m_TargetFrameTime = other.m_TargetFrameTime;
        m_FrameClock = other.m_FrameClock;

        if (m_Handle) {
            glfwSetWindowUserPointer(m_Handle, this);
            glfwMakeContextCurrent(m_Handle);
        }
    }

    return *this;
}

void Window::Create(
    unsigned int width, unsigned int height, const char* title, Mode mode,
    Style style, State state
) {
    // creating over an existing window replaces it
    if (m_Handle) {
        FinishPendingResize(m_Handle);
        glfwDestroyWindow(m_Handle);
        m_Handle = nullptr;
        m_EventQueue.clear();
    }

    // init glfw
    if (!glfwInit()) {
        throw std::runtime_error("failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // resizability
    glfwWindowHint(GLFW_RESIZABLE, style != Style::Close);

    // stay hidden until positioned, so the window doesn't flash at the default position
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    m_Handle = glfwCreateWindow(
        width, height, title,
        state == State::Fullscreen ? glfwGetPrimaryMonitor() : nullptr, nullptr
    );

    // don't leak the hint into windows created outside of GLIM
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

    if (!m_Handle) {
        glfwTerminate();
        throw std::runtime_error("failed to create window");
    }

    m_Fullscreen = state == State::Fullscreen;

    m_MouseVisible = true;
    m_MouseCaptured = false;

    const Vector2u desktopSize = VideoMode::GetDesktopMode().Size;
    const Vector2u defaultSize = Vector2f(desktopSize) / 1.5f;

    // size in case the window begin with fullscreen mode
    // in that case use some defaults
    m_LastSize = defaultSize;
    m_LastPosition = (desktopSize - defaultSize) / 2;

    // center on primary monitor
    SetPosition(Vector2i(
        (static_cast<int>(desktopSize.x) - static_cast<int>(width)) / 2,
        (static_cast<int>(desktopSize.y) - static_cast<int>(height)) / 2
    ));

    glfwMakeContextCurrent(m_Handle);

    registerEventCallbacks();
    InstallLiveResize(m_Handle);

    // init glew
    const GLenum glewStatus = glewInit();

    if (glewStatus != GLEW_OK) {
        const std::string message = std::string("failed to initialize GLEW: ")
            + reinterpret_cast<const char*>(glewGetErrorString(glewStatus));

        glfwDestroyWindow(m_Handle);
        glfwTerminate();
        m_Handle = nullptr;

        throw std::runtime_error(message);
    }

    // configure
    if (mode == Mode::Mode3D) {
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
    } else if (mode == Mode::Mode2D) {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glfwSwapInterval(0);

    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // init input devices
    Mouse::init(m_Handle);

    glfwShowWindow(m_Handle);

    Clear();
    Display();
}

void Window::SetAspect(unsigned int num, unsigned int denom) {
    assert(m_Handle && "window not created yet");

    const bool enabled = num && denom;
    glfwSetWindowAspectRatio(m_Handle,
        enabled ? static_cast<int>(num) : GLFW_DONT_CARE,
        enabled ? static_cast<int>(denom) : GLFW_DONT_CARE
    );
}

void Window::SetLimits(Vector2u minSize, Vector2u maxSize) {
    assert(m_Handle && "window not created yet");

    glfwSetWindowSizeLimits(m_Handle,
        minSize.x ? static_cast<int>(minSize.x) : GLFW_DONT_CARE,
        minSize.y ? static_cast<int>(minSize.y) : GLFW_DONT_CARE,
        maxSize.x ? static_cast<int>(maxSize.x) : GLFW_DONT_CARE,
        maxSize.y ? static_cast<int>(maxSize.y) : GLFW_DONT_CARE
    );
}

void Window::SetSize(Vector2u size) {
    assert(m_Handle && "window not created yet");
    glfwSetWindowSize(m_Handle, static_cast<int>(size.x), static_cast<int>(size.y));
}

void Window::SetPosition(Vector2i position) {
    assert(m_Handle && "window not created yet");
    glfwSetWindowPos(m_Handle, position.x, position.y);
}

void Window::SetMetadata(const std::string& metadata) {
    assert(m_Handle && "window not created yet");

    std::string title = glfwGetWindowTitle(m_Handle);

    std::size_t separatorPos = title.find(" | ");
    if (separatorPos != std::string::npos) {
        title = title.substr(0, separatorPos);
    }

    title += " | " + metadata;

    SetTitle(title);
}

void Window::SetTitle(const std::string& title) {
    assert(m_Handle && "window not created yet");

    glfwSetWindowTitle(m_Handle, title.c_str());
}

void Window::SetMouseCaptured(bool captured) {
    assert(m_Handle && "window not created yet");

    m_MouseCaptured = captured;
    applyCursorMode();

    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(m_Handle, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }

    Mouse::s_LastPosition = Mouse::GetPosition(m_Handle);
}

bool Window::IsMouseCaptured() const {
    return m_MouseCaptured;
}

void Window::SetOpacity(float opacity) {
    assert(m_Handle && "window not created yet");
    glfwSetWindowOpacity(m_Handle, std::clamp(opacity, 0.f, 1.f));
}

void Window::SetAlwaysOnTop(bool alwaysOnTop) {
    assert(m_Handle && "window not created yet");
    glfwSetWindowAttrib(m_Handle, GLFW_FLOATING, alwaysOnTop ? GLFW_TRUE : GLFW_FALSE);
}

void Window::SetBorderless(bool borderless) {
    assert(m_Handle && "window not created yet");
    glfwSetWindowAttrib(m_Handle, GLFW_DECORATED, borderless ? GLFW_FALSE : GLFW_TRUE);
}

void Window::RequestAttention() {
    assert(m_Handle && "window not created yet");
    glfwRequestWindowAttention(m_Handle);
}

void Window::SetMouseVisible(bool visible) {
    assert(m_Handle && "window not created yet");

    m_MouseVisible = visible;
    applyCursorMode();
}

void Window::applyCursorMode() {
    glfwSetInputMode(
        m_Handle, GLFW_CURSOR,
        m_MouseCaptured ? GLFW_CURSOR_DISABLED :
        m_MouseVisible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_HIDDEN
    );
}

void Window::SetFramerateLimit(unsigned int fps) {
    m_TargetFrameTime = fps ? (1.f / static_cast<float>(fps)) : 0.f;
}

void Window::SetVsync(bool vsync) {
    assert(m_Handle && "window not created yet");

    m_Vsync = vsync;
    glfwSwapInterval(vsync);
}

void Window::SetKeyRepeatEnabled(bool state) {
    m_KeyRepeatEnabled = state;
}

void Window::SetFullscreen(bool fullscreen) {
    assert(m_Handle && "window not created yet");

    if (fullscreen == m_Fullscreen) return;

    if (fullscreen) {
        m_LastSize = GetSize();
        m_LastPosition = GetPosition();

        const VideoMode desktopMode = VideoMode::GetDesktopMode();

        glfwSetWindowMonitor(
            m_Handle, glfwGetPrimaryMonitor(), 0, 0,
            desktopMode.Size.x, desktopMode.Size.y,
            desktopMode.RefreshRate
        );
    } else {
        glfwSetWindowMonitor(
            m_Handle, nullptr, m_LastPosition.x, m_LastPosition.y,
            static_cast<int>(m_LastSize.x), static_cast<int>(m_LastSize.y),
            0
        );
    }

    m_Fullscreen = fullscreen;

    glfwSwapInterval(m_Vsync);
}

void Window::ToggleFullscreen() {
    SetFullscreen(!m_Fullscreen);
}

void Window::Maximize() {
    assert(m_Handle && "window not created yet");
    glfwMaximizeWindow(m_Handle);
}

void Window::Minimize() {
    assert(m_Handle && "window not created yet");
    glfwIconifyWindow(m_Handle);
}

void Window::Restore() {
    assert(m_Handle && "window not created yet");
    glfwRestoreWindow(m_Handle);
}

std::optional<Event> Window::PollEvents() {
    // start polling events
    if (m_EventQueue.empty()) {
        if (TakeEndOfBatch()) return std::nullopt;
        PumpEvents();
    }

    // still empty, return
    if (m_EventQueue.empty()) {
        TakeEndOfBatch();
        return std::nullopt;
    }

    Event e = std::move(m_EventQueue.front());
    m_EventQueue.pop_front();

    return e;
}

void Window::Clear(Color clearColor, bool clearDf) {
    assert(m_Handle && "window not created yet");

    glClearColor(clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    glClear(clearDf ? (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT) : GL_COLOR_BUFFER_BIT);
}

void Window::Display() {
    assert(m_Handle && "window not created yet");

    glfwSwapBuffers(m_Handle);

    if (m_TargetFrameTime > 0.f) {
        const float remaining = m_TargetFrameTime - m_FrameClock.GetElapsedTime();

        // sleep through most of the wait, then spin for the last bit to hit the target precisely
        if (remaining > FrameSleepMargin) {
            std::this_thread::sleep_for(std::chrono::duration<float>(remaining - FrameSleepMargin));
        }

        while (m_FrameClock.GetElapsedTime() < m_TargetFrameTime);
    }

    m_FrameClock.Restart();
}

void Window::CaptureCloseEvent(bool capture) {
    m_CaptureCloseEvent = capture;
}

void Window::Close() {
    if (m_Handle) glfwSetWindowShouldClose(m_Handle, true);
}

Vector2u Window::GetSize() const {
    assert(m_Handle && "window not created yet");

    int w, h;
    glfwGetWindowSize(m_Handle, &w, &h);

    return Vector2u(static_cast<unsigned int>(w), static_cast<unsigned int>(h));
}

float Window::GetAspect() const {
    assert(m_Handle && "window not created yet");

    int w, h;
    glfwGetWindowSize(m_Handle, &w, &h);

    return static_cast<float>(w) / static_cast<float>(h);
}

Vector2u Window::GetFramebufferSize() const {
    assert(m_Handle && "window not created yet");

    int w, h;
    glfwGetFramebufferSize(m_Handle, &w, &h);

    return Vector2u(static_cast<unsigned int>(w), static_cast<unsigned int>(h));
}

Vector2i Window::GetPosition() const {
    assert(m_Handle && "window not created yet");

    int x, y;
    glfwGetWindowPos(m_Handle, &x, &y);

    return Vector2i(x, y);
}

bool Window::IsOpen() const {
    assert(m_Handle && "window not created yet");
    return !glfwWindowShouldClose(m_Handle);
}
