#include "yds_sdl_opengl_context.h"

#include "yds_opengl_device.h"
#include "yds_sdl_window_system.h"

#include <SDL.h>

#include <chrono>
#include <thread>

ysSdlOpenGLContext::ysSdlOpenGLContext() : ysOpenGLVirtualContext(ysWindowSystemObject::Platform::Sdl) {
    m_context = nullptr;
}

ysSdlOpenGLContext::~ysSdlOpenGLContext() {
    /* void */
}

ysError ysSdlOpenGLContext::CreateRenderingContext(ysOpenGLDevice *device, ysWindow *window) {
    YDS_ERROR_DECLARE("CreateRenderingContext");

    SDL_Window *sdlWindow = static_cast<ysSdlWindow *>(window)->GetSdlWindow();
    m_context = SDL_GL_CreateContext(sdlWindow);
    if (m_context == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Could not create GL context: %s", SDL_GetError());
        return YDS_ERROR_RETURN(ysError::CouldNotCreateContext);
    }

    SDL_GL_SetSwapInterval(1);

    m_targetWindow = window;
    m_isRealContext = true;
    device->UpdateContext();

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlOpenGLContext::DestroyContext() {
    YDS_ERROR_DECLARE("DestroyContext");

    SDL_GL_MakeCurrent(nullptr, nullptr);
    if (m_context != nullptr) SDL_GL_DeleteContext(m_context);

    m_context = nullptr;
    m_isRealContext = false;

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlOpenGLContext::SetContextMode(ContextMode mode) {
    YDS_ERROR_DECLARE("SetContextMode");

    GetWindow()->SetWindowStyle(
        mode == ContextMode::Fullscreen
            ? ysWindow::WindowStyle::Fullscreen
            : ysWindow::WindowStyle::Windowed);

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlOpenGLContext::SetContext(ysRenderingContext *realContext) {
    YDS_ERROR_DECLARE("SetContext");

    int result;
    if (realContext != nullptr) {
        result = SDL_GL_MakeCurrent(
            static_cast<ysSdlWindow *>(GetWindow())->GetSdlWindow(),
            static_cast<ysSdlOpenGLContext *>(realContext)->m_context);
    }
    else {
        result = SDL_GL_MakeCurrent(nullptr, nullptr);
    }

    if (result != 0) return YDS_ERROR_RETURN(ysError::CouldNotActivateContext);

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlOpenGLContext::Present() {
    YDS_ERROR_DECLARE("Present");

    SDL_Window *window = static_cast<ysSdlWindow *>(GetWindow())->GetSdlWindow();
    SDL_GL_SwapWindow(window);

    // macOS doesn't throttle buffer swaps for windows that can't be seen, which
    // would otherwise turn the main loop into a busy loop.
    if ((SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED)) != 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }

    return YDS_ERROR_RETURN(ysError::None);
}
