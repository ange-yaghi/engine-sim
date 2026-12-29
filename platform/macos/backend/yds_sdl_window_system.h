#ifndef YDS_SDL_WINDOW_SYSTEM_H
#define YDS_SDL_WINDOW_SYSTEM_H

#include "yds_input_system.h"
#include "yds_window.h"
#include "yds_window_system.h"

struct SDL_Window;
union SDL_Event;

// All sizes and mouse positions exposed by these classes are in physical
// pixels, which matches the DPI-aware behavior of the Windows backend.

class ysSdlMonitor : public ysMonitor {
public:
    ysSdlMonitor();
    virtual ~ysSdlMonitor();
};

class ysSdlWindow : public ysWindow {
public:
    ysSdlWindow();
    virtual ~ysSdlWindow();

    using ysWindow::InitializeWindow;
    virtual ysError InitializeWindow(
        ysWindow *parent, const char *title, WindowStyle style,
        int x, int y, int width, int height, ysMonitor *monitor) override;

    virtual void Close() override;
    virtual void SetState(WindowState state = WindowState::Visible) override;
    virtual void SetTitle(const char *title) override;
    virtual bool SetWindowStyle(WindowStyle style) override;
    virtual bool IsVisible() override;

    virtual int GetScreenWidth() const override;
    virtual int GetScreenHeight() const override;
    virtual void ScreenToLocal(int &x, int &y) const override;

    // Physical pixels per logical point
    float GetPixelScale() const;

    SDL_Window *GetSdlWindow() const { return m_window; }

protected:
    SDL_Window *m_window;
};

class ysSdlInputDevice : public ysInputDevice {
public:
    ysSdlInputDevice();
    ysSdlInputDevice(InputDeviceType type);

    // ysInputDevice isn't polymorphic and is freed through a base pointer, so
    // this class must not introduce a vtable.
    ~ysSdlInputDevice();
};

class ysSdlInputSystem : public ysInputSystem {
public:
    ysSdlInputSystem();
    virtual ~ysSdlInputSystem();

    void ProcessEvent(const SDL_Event &event, ysSdlWindow *window);

protected:
    virtual ysError CreateDevices() override;
    virtual ysInputDevice *CreateDevice(ysInputDevice::InputDeviceType type, int id) override;

    ysKeyboard *m_keyboard;
    ysMouse *m_mouse;
    float m_wheelRemainder;
};

class ysSdlWindowSystem : public ysWindowSystem {
public:
    ysSdlWindowSystem();
    virtual ~ysSdlWindowSystem();

    virtual ysError NewWindow(ysWindow **window) override;
    virtual ysMonitor *NewMonitor() override;
    virtual void SurveyMonitors() override;
    virtual void ProcessMessages() override;
    virtual void SetCursorVisible(bool visible) override;
    virtual void ConfineCursor(ysWindow *window) override;
    virtual void ReleaseCursor() override;

protected:
    ysSdlWindow *FindWindow(unsigned int id);
};

#endif /* YDS_SDL_WINDOW_SYSTEM_H */
