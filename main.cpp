// VSyinc Limiter - GTA San Andreas Android (AML)
// Controls EGL VSync only. Does not modify GTA SA's internal FPS limiter.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <EGL/egl.h>
#include <dlfcn.h>

MYMODCFGNAME(net.drezz.vsyinclimiter, VSyincLimiter, 1.0, Drezz, net.drezz.VSyincLimiter)
NEEDGAME(com.rockstargames.gtasa)

static ConfigEntry* g_vsyincSetting = nullptr;

DECL_HOOK(EGLBoolean, SwapBuffers, EGLDisplay display, EGLSurface surface)
{
    static EGLSurface configuredSurface = EGL_NO_SURFACE;
    static int configuredInterval = -1;
    const int interval = (g_vsyincSetting && g_vsyincSetting->GetInt() == 1) ? 1 : 0;

    if(configuredSurface != surface || configuredInterval != interval)
    {
        if(eglSwapInterval(display, interval) == EGL_TRUE)
        {
            configuredSurface = surface;
            configuredInterval = interval;
            logger->Info("EGL swap interval applied: %d", interval);
        }
        else
        {
            logger->Error("eglSwapInterval(%d) failed", interval);
        }
    }

    return SwapBuffers(display, surface);
}

ON_MOD_LOAD()
{
    logger->SetTag("VSyincLimiter");

    g_vsyincSetting = cfg->Bind("VSyinc", 0, "General");
    if(g_vsyincSetting)
        g_vsyincSetting->Clamp(0, 1);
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
