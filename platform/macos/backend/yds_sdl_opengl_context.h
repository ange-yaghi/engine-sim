#ifndef YDS_SDL_OPENGL_CONTEXT_H
#define YDS_SDL_OPENGL_CONTEXT_H

#include "yds_opengl_context.h"

class ysOpenGLDevice;

class ysSdlOpenGLContext : public ysOpenGLVirtualContext {
public:
    ysSdlOpenGLContext();
    virtual ~ysSdlOpenGLContext();

    ysError CreateRenderingContext(ysOpenGLDevice *device, ysWindow *window);

    virtual ysError DestroyContext() override;
    virtual ysError SetContextMode(ContextMode mode) override;
    virtual ysError SetContext(ysRenderingContext *realContext) override;
    virtual ysError Present() override;

protected:
    void *m_context;
};

#endif /* YDS_SDL_OPENGL_CONTEXT_H */
