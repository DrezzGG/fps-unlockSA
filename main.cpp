// VSyinc Limiter - GTA San Andreas Android (AML)
// Controls EGL VSync only. Does not modify GTA SA's internal FPS limiter.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <EGL/egl.h>
#include <dlfcn.h>

#include "isautils.h"

MYMODCFGNAME(net.drezz.vsyinclimiter, VSyincLimiter, 1.0, Drezz, net.drezz.VSyincLimiter)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

static ConfigEntry* g_vsyincSetting = nullptr;

static const char* g_vsyincOptions[] =
{
    "Off (FPS Unlocked)",
    "On (VSync)"
};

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

static void OnVSyncSettingChanged(int oldValue, int newValue, void* data)
{
    if(!g_vsyincSetting) return;

    newValue = (newValue != 0) ? 1 : 0;
    g_vsyincSetting->SetInt(newValue);
    cfg->Save();

    logger->Info("VSyinc setting changed: %d", newValue);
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

ON_ALL_MODS_LOAD()
{
    ISAUtils* sautils = (ISAUtils*)GetInterface("SAUtils");
    if(!sautils)
    {
        logger->Error("SAUtils interface not found; Game settings entry was not registered");
        return;
    }

    const int currentValue = g_vsyincSetting ? g_vsyincSetting->GetInt() : 0;
    sautils->AddClickableItem(
        SetType_Game,
        "VSyinc",
        currentValue,
        0,
        1,
        g_vsyincOptions,
        OnVSyncSettingChanged,
        nullptr
    );

    logger->Info("VSyinc setting registered in GTA SA Game settings");
}
