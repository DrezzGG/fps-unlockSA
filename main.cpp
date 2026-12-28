// UnlockFPS - GTA San Andreas Android (AML)
// Purpose: disable EGL VSync only. No FPS cap modification.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <EGL/egl.h>
#include <dlfcn.h>

MYMODCFG(net.unlockfps.sa, UnlockFPS, 1.0, Drezz)
NEEDGAME(com.rockstargames.gtasa)

static bool g_disableVSync = true;

// Apply swap interval zero when the EGL surface changes.
DECL_HOOK(EGLBoolean, SwapBuffers, EGLDisplay display, EGLSurface surface)
{
    static EGLSurface configuredSurface = EGL_NO_SURFACE;

    if(g_disableVSync && configuredSurface != surface)
    {
        if(eglSwapInterval(display, 0) == EGL_TRUE)
        {
            configuredSurface = surface;
            logger->Info("VSync disabled for EGL surface");
        }
        else
        {
            logger->Error("eglSwapInterval(0) failed");
        }
    }

    return SwapBuffers(display, surface);
}

ON_MOD_LOAD()
{
    logger->SetTag("UnlockFPS");

    g_disableVSync = cfg->GetBool("DisableVSync", true, "Settings");
    cfg->Save();

    void* eglHandle = dlopen("libEGL.so", RTLD_NOW);
    void* swapBuffers = eglHandle ? dlsym(eglHandle, "eglSwapBuffers") : nullptr;

    if(swapBuffers)
    {
        HOOK(SwapBuffers, swapBuffers);
        logger->Info("EGL swap hook installed");
    }
    else
    {
        logger->Error("eglSwapBuffers symbol not found");
    }
}
