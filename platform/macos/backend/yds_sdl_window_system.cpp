#include "yds_sdl_window_system.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>

namespace {
    // Windows reports 120 units for each notch of the mouse wheel
    constexpr float WheelDelta = 120.0f;

    ysKey::Code Offset(ysKey::Code base, int offset) {
        return static_cast<ysKey::Code>(static_cast<int>(base) + offset);
    }

    ysKey::Code TranslateKey(SDL_Keycode key) {
        if (key >= SDLK_a && key <= SDLK_z) return Offset(ysKey::Code::A, key - SDLK_a);
        if (key >= SDLK_0 && key <= SDLK_9) return Offset(ysKey::Code::N0, key - SDLK_0);
        if (key >= SDLK_F1 && key <= SDLK_F12) return Offset(ysKey::Code::F1, key - SDLK_F1);
        if (key >= SDLK_KP_1 && key <= SDLK_KP_9) return Offset(ysKey::Code::Numpad1, key - SDLK_KP_1);

        switch (key) {
        case SDLK_BACKSPACE: return ysKey::Code::Back;
        case SDLK_TAB: return ysKey::Code::Tab;
        case SDLK_RETURN: return ysKey::Code::Return;
        case SDLK_KP_ENTER: return ysKey::Code::Return;
        case SDLK_LSHIFT: return ysKey::Code::Shift;
        case SDLK_RSHIFT: return ysKey::Code::Shift;
        case SDLK_LCTRL: return ysKey::Code::Control;
        case SDLK_RCTRL: return ysKey::Code::Control;
        case SDLK_LALT: return ysKey::Code::Menu;
        case SDLK_RALT: return ysKey::Code::Menu;
        case SDLK_LGUI: return ysKey::Code::LeftWin;
        case SDLK_RGUI: return ysKey::Code::RightWin;
        case SDLK_CAPSLOCK: return ysKey::Code::CapsLock;
        case SDLK_ESCAPE: return ysKey::Code::Escape;
        case SDLK_SPACE: return ysKey::Code::Space;
        case SDLK_PAGEUP: return ysKey::Code::PageUp;
        case SDLK_PAGEDOWN: return ysKey::Code::PageDown;
        case SDLK_END: return ysKey::Code::End;
        case SDLK_HOME: return ysKey::Code::Home;
        case SDLK_LEFT: return ysKey::Code::Left;
        case SDLK_UP: return ysKey::Code::Up;
        case SDLK_RIGHT: return ysKey::Code::Right;
        case SDLK_DOWN: return ysKey::Code::Down;
        case SDLK_INSERT: return ysKey::Code::Insert;
        case SDLK_DELETE: return ysKey::Code::Delete;
        case SDLK_KP_0: return ysKey::Code::Numpad0;
        case SDLK_KP_PLUS: return ysKey::Code::Add;
        case SDLK_KP_MINUS: return ysKey::Code::Subtract;
        case SDLK_KP_MULTIPLY: return ysKey::Code::Multiply;
        case SDLK_KP_DIVIDE: return ysKey::Code::Divide;
        case SDLK_KP_PERIOD: return ysKey::Code::Decimal;
        case SDLK_EQUALS: return ysKey::Code::OEM_Plus;
        case SDLK_COMMA: return ysKey::Code::OEM_Comma;
        case SDLK_MINUS: return ysKey::Code::OEM_Minus;
        case SDLK_PERIOD: return ysKey::Code::OEM_Period;
        case SDLK_SEMICOLON: return ysKey::Code::OEM_1;
        case SDLK_SLASH: return ysKey::Code::OEM_2;
        case SDLK_BACKQUOTE: return ysKey::Code::OEM_3;
        case SDLK_LEFTBRACKET: return ysKey::Code::OEM_4;
        case SDLK_BACKSLASH: return ysKey::Code::OEM_5;
        case SDLK_RIGHTBRACKET: return ysKey::Code::OEM_6;
        case SDLK_QUOTE: return ysKey::Code::OEM_7;
        default: return ysKey::Code::Undefined;
        }
    }

    bool TranslateButton(Uint8 button, ysMouse::Button *target) {
        switch (button) {
        case SDL_BUTTON_LEFT: *target = ysMouse::Button::Left; return true;
        case SDL_BUTTON_RIGHT: *target = ysMouse::Button::Right; return true;
        case SDL_BUTTON_MIDDLE: *target = ysMouse::Button::Middle; return true;
        case SDL_BUTTON_X1: *target = ysMouse::Button::Aux_1; return true;
        case SDL_BUTTON_X2: *target = ysMouse::Button::Aux_2; return true;
        default: return false;
        }
    }
}

// ------------------------------------------------------------------ Monitor

ysSdlMonitor::ysSdlMonitor() : ysMonitor(Platform::Sdl) {
    InitializeDeviceName(256);
}

ysSdlMonitor::~ysSdlMonitor() {
    /* void */
}

// ------------------------------------------------------------------- Window

ysSdlWindow::ysSdlWindow() : ysWindow(Platform::Sdl) {
    m_window = nullptr;
}

ysSdlWindow::~ysSdlWindow() {
    if (m_window != nullptr) SDL_DestroyWindow(m_window);
}

ysError ysSdlWindow::InitializeWindow(
    ysWindow *parent, const char *title, WindowStyle style,
    int x, int y, int width, int height, ysMonitor *monitor)
{
    YDS_ERROR_DECLARE("InitializeWindow");

    if (!CheckCompatibility(parent)) return YDS_ERROR_RETURN(ysError::IncompatiblePlatforms);

    YDS_NESTED_ERROR_CALL(
        ysWindow::InitializeWindow(parent, title, style, x, y, width, height, monitor));

    // Leave room for the menu bar and the Dock
    SDL_Rect usable;
    if (SDL_GetDisplayUsableBounds(0, &usable) == 0) {
        width = std::min(width, usable.w);
        height = std::min(height, usable.h - 28);
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (style == WindowStyle::Fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    else if (style == WindowStyle::Popup) flags |= SDL_WINDOW_BORDERLESS;

    m_window = SDL_CreateWindow(
        title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
    if (m_window == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Could not create window: %s", SDL_GetError());
        return YDS_ERROR_RETURN(ysError::CouldNotCreateContext);
    }

    m_windowState = WindowState::Visible;
    m_width = GetScreenWidth();
    m_height = GetScreenHeight();

    SDL_RaiseWindow(m_window);

    return YDS_ERROR_RETURN(ysError::None);
}

void ysSdlWindow::Close() {
    // The SDL window is kept until destruction since the GL context uses it
    ysWindow::Close();
    if (m_window != nullptr) SDL_HideWindow(m_window);
}

void ysSdlWindow::SetState(WindowState state) {
    ysWindow::SetState(state);
    if (m_window == nullptr) return;

    switch (state) {
    case WindowState::Visible: SDL_ShowWindow(m_window); break;
    case WindowState::Hidden: SDL_HideWindow(m_window); break;
    case WindowState::Maximized: SDL_MaximizeWindow(m_window); break;
    case WindowState::Minimized: SDL_MinimizeWindow(m_window); break;
    default: break;
    }
}

void ysSdlWindow::SetTitle(const char *title) {
    ysWindow::SetTitle(title);
    if (m_window != nullptr) SDL_SetWindowTitle(m_window, title);
}

bool ysSdlWindow::SetWindowStyle(WindowStyle style) {
    if (m_window == nullptr) return false;
    if (!ysWindow::SetWindowStyle(style)) return false;

    // The resulting resize arrives as an event
    SDL_SetWindowFullscreen(
        m_window,
        style == WindowStyle::Fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SDL_SetWindowBordered(m_window, style == WindowStyle::Popup ? SDL_FALSE : SDL_TRUE);

    return true;
}

bool ysSdlWindow::IsVisible() {
    if (m_window == nullptr) return false;
    return (SDL_GetWindowFlags(m_window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED)) == 0;
}

int ysSdlWindow::GetScreenWidth() const {
    int width = 0;
    if (m_window != nullptr) SDL_GL_GetDrawableSize(m_window, &width, nullptr);
    return width;
}

int ysSdlWindow::GetScreenHeight() const {
    int height = 0;
    if (m_window != nullptr) SDL_GL_GetDrawableSize(m_window, nullptr, &height);
    return height;
}

float ysSdlWindow::GetPixelScale() const {
    int width = 0;
    if (m_window != nullptr) SDL_GetWindowSize(m_window, &width, nullptr);
    return width > 0 ? GetScreenWidth() / static_cast<float>(width) : 1.0f;
}

void ysSdlWindow::ScreenToLocal(int &x, int &y) const {
    // Mouse events are already window-relative; only the y-axis is flipped
    y = GetScreenHeight() - y;
}

// -------------------------------------------------------------------- Input

ysSdlInputDevice::ysSdlInputDevice()
    : ysInputDevice(Platform::Sdl, InputDeviceType::UNKNOWN) { /* void */ }

ysSdlInputDevice::ysSdlInputDevice(InputDeviceType type)
    : ysInputDevice(Platform::Sdl, type) { /* void */ }

ysSdlInputDevice::~ysSdlInputDevice() {
    /* void */
}

ysSdlInputSystem::ysSdlInputSystem() : ysInputSystem(Platform::Sdl) {
    m_keyboard = nullptr;
    m_mouse = nullptr;
    m_wheelRemainder = 0.0f;
}

ysSdlInputSystem::~ysSdlInputSystem() {
    /* void */
}

ysError ysSdlInputSystem::CreateDevices() {
    YDS_ERROR_DECLARE("CreateDevices");

    m_keyboard = CreateDevice(ysInputDevice::InputDeviceType::KEYBOARD, 0)->GetAsKeyboard();
    m_mouse = CreateDevice(ysInputDevice::InputDeviceType::MOUSE, 0)->GetAsMouse();

    return YDS_ERROR_RETURN(ysError::None);
}

ysInputDevice *ysSdlInputSystem::CreateDevice(ysInputDevice::InputDeviceType type, int id) {
    // SDL merges all physical devices, so one device of each type is enough
    ysSdlInputDevice *device = m_inputDeviceArray.NewGeneric<ysSdlInputDevice>();
    device->SetName(type == ysInputDevice::InputDeviceType::KEYBOARD ? "KEYBOARD" : "MOUSE");
    device->SetType(type);
    device->SetDeviceID(id);
    device->SetGeneric(false);
    device->SetConnected(true);

    RegisterDevice(device);

    return device;
}

void ysSdlInputSystem::ProcessEvent(const SDL_Event &event, ysSdlWindow *window) {
    if (m_keyboard == nullptr || m_mouse == nullptr) return;

    const float scale = window != nullptr ? window->GetPixelScale() : 1.0f;

    switch (event.type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
    {
        if (event.key.repeat != 0) break;

        const ysKey::Code key = TranslateKey(event.key.keysym.sym);
        if (key == ysKey::Code::Undefined) break;

        m_keyboard->SetKeyState(
            key,
            event.type == SDL_KEYDOWN
                ? ysKey::State::DownTransition
                : ysKey::State::UpTransition,
            ysKey::Variation::Undefined);
        break;
    }
    case SDL_MOUSEMOTION:
        m_mouse->SetOsPosition(
            static_cast<int>(event.motion.x * scale),
            static_cast<int>(event.motion.y * scale));
        m_mouse->UpdatePosition(
            static_cast<int>(event.motion.xrel * scale),
            static_cast<int>(event.motion.yrel * scale));
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    {
        ysMouse::Button button;
        if (!TranslateButton(event.button.button, &button)) break;

        m_mouse->SetOsPosition(
            static_cast<int>(event.button.x * scale),
            static_cast<int>(event.button.y * scale));
        m_mouse->UpdateButton(
            button,
            event.type == SDL_MOUSEBUTTONDOWN
                ? ysMouse::ButtonState::DownTransition
                : ysMouse::ButtonState::UpTransition);
        break;
    }
    case SDL_MOUSEWHEEL:
    {
        // Trackpads scroll by fractions of a notch
        m_wheelRemainder += event.wheel.preciseY * WheelDelta;
        const int delta = static_cast<int>(m_wheelRemainder);
        m_wheelRemainder -= delta;
        m_mouse->UpdateWheel(delta);
        break;
    }
    default:
        break;
    }
}

// ------------------------------------------------------------ Window system

ysSdlWindowSystem::ysSdlWindowSystem() : ysWindowSystem(Platform::Sdl) {
    SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "1");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Could not initialize video: %s", SDL_GetError());
    }
}

ysSdlWindowSystem::~ysSdlWindowSystem() {
    m_windowArray.Clear();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

ysError ysSdlWindowSystem::NewWindow(ysWindow **window) {
    YDS_ERROR_DECLARE("NewWindow");

    if (window == nullptr) return YDS_ERROR_RETURN(ysError::InvalidParameter);
    *window = m_windowArray.NewGeneric<ysSdlWindow>();

    return YDS_ERROR_RETURN(ysError::None);
}

ysMonitor *ysSdlWindowSystem::NewMonitor() {
    return m_monitorArray.NewGeneric<ysSdlMonitor>();
}

void ysSdlWindowSystem::SurveyMonitors() {
    ysWindowSystem::SurveyMonitors();

    const int count = SDL_GetNumVideoDisplays();
    for (int i = 0; i < count; ++i) {
        SDL_Rect bounds;
        SDL_DisplayMode mode;
        if (SDL_GetDisplayBounds(i, &bounds) != 0) continue;
        if (SDL_GetDesktopDisplayMode(i, &mode) != 0) continue;

        const char *name = SDL_GetDisplayName(i);

        ysMonitor *monitor = NewMonitor();
        monitor->SetOrigin(bounds.x, bounds.y);
        monitor->SetLogicalSize(bounds.w, bounds.h);
        monitor->SetPhysicalSize(mode.w, mode.h);
        monitor->SetDeviceName(name != nullptr ? name : "");
        monitor->CalculateScaling();
    }
}

void ysSdlWindowSystem::ProcessMessages() {
    ysSdlInputSystem *input = static_cast<ysSdlInputSystem *>(GetInputSystem());

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT:
            for (int i = 0; i < GetWindowCount(); ++i) {
                GetWindow(i)->OnCloseWindow();
                GetWindow(i)->Close();
            }
            break;
        case SDL_WINDOWEVENT:
        {
            ysSdlWindow *window = FindWindow(event.window.windowID);
            if (window == nullptr) break;

            switch (event.window.event) {
            case SDL_WINDOWEVENT_SIZE_CHANGED:
                window->OnResizeWindow(window->GetScreenWidth(), window->GetScreenHeight());
                break;
            case SDL_WINDOWEVENT_MOVED:
                window->OnMoveWindow(event.window.data1, event.window.data2);
                break;
            case SDL_WINDOWEVENT_FOCUS_GAINED:
                window->OnActivate();
                break;
            case SDL_WINDOWEVENT_FOCUS_LOST:
                window->OnDeactivate();
                break;
            case SDL_WINDOWEVENT_CLOSE:
                window->OnCloseWindow();
                window->Close();
                break;
            default:
                break;
            }
            break;
        }
        default:
            if (input != nullptr) {
                input->ProcessEvent(
                    event,
                    GetWindowCount() > 0 ? static_cast<ysSdlWindow *>(GetWindow(0)) : nullptr);
            }
            break;
        }
    }
}

void ysSdlWindowSystem::SetCursorVisible(bool visible) {
    // Called every frame
    if (visible == IsMouseVisible()) return;

    ysWindowSystem::SetCursorVisible(visible);
    SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE);
}

void ysSdlWindowSystem::ConfineCursor(ysWindow *window) {
    if (IsCursorConfined()) return;

    ysWindowSystem::ConfineCursor(window);
    SDL_SetWindowGrab(static_cast<ysSdlWindow *>(window)->GetSdlWindow(), SDL_TRUE);
}

void ysSdlWindowSystem::ReleaseCursor() {
    if (!IsCursorConfined()) return;

    ysWindowSystem::ReleaseCursor();
    SDL_Window *grabbed = SDL_GetGrabbedWindow();
    if (grabbed != nullptr) SDL_SetWindowGrab(grabbed, SDL_FALSE);
}

ysSdlWindow *ysSdlWindowSystem::FindWindow(unsigned int id) {
    for (int i = 0; i < GetWindowCount(); ++i) {
        ysSdlWindow *window = static_cast<ysSdlWindow *>(GetWindow(i));
        if (window->GetSdlWindow() != nullptr && SDL_GetWindowID(window->GetSdlWindow()) == id) {
            return window;
        }
    }

    return nullptr;
}
