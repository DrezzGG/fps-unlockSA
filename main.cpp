// Drezz Booster - GTA San Andreas Android (AML)
// Framerate slider: 20-119 FPS, 120 = Unlimited.
// The Unlimited sentinel maps to a native frame-limit value of 0.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <EGL/egl.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>

#include "isautils.h"

MYMODCFGNAME(net.drezz.vsyinclimiter, VSyincLimiter, 1.1, Drezz, net.drezz.VSyincLimiter)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

static ConfigEntry* g_framerateSetting = nullptr;
static uintptr_t g_gtasa = 0;

static char g_framerateText[24] = {0};

static int ClampFramerate(int value)
{
    if(value < 20) return 20;
    if(value > 120) return 120;
    return value;
}

static bool ApplyNativeFramerate(int value)
{
    if(!g_gtasa)
    {
        logger->Error("Cannot apply Framerate: libGTASA.so is not available");
        return false;
    }

    value = ClampFramerate(value);

    // 120 is a UI sentinel for Unlimited, not a 120 FPS cap.
    const uint32_t nativeLimit = (value == 120) ? 0u : (uint32_t)value;

#ifdef AML32
    const uintptr_t firstLimit = g_gtasa + 0x5E4978;
    const uintptr_t secondLimit = g_gtasa + 0x5E4990;

    aml->Unprot(firstLimit, sizeof(uint8_t));
    aml->Unprot(secondLimit, sizeof(uint8_t));

    *(volatile uint8_t*)firstLimit = (uint8_t)nativeLimit;
    *(volatile uint8_t*)secondLimit = (uint8_t)nativeLimit;
#else
    // MOV W9, #nativeLimit. This matches the ARM64 immediate patch used
    // by GTA:SA More Settings for the same two frame-limit sites.
    const uint32_t limitInstruction = 0x52800009u | (nativeLimit << 5);
    aml->Write32(g_gtasa + 0x70A38C, limitInstruction);
    aml->Write32(g_gtasa + 0x70A458, limitInstruction);
#endif

    if(value == 120)
        logger->Info("Framerate applied: Unlimited");
    else
        logger->Info("Framerate applied: %d FPS", value);
    return true;
}

static void OnFramerateChanged(int oldValue, int newValue, void* data)
{
    if(!g_framerateSetting) return;

    newValue = ClampFramerate(newValue);
    g_framerateSetting->SetInt(newValue);

    if(ApplyNativeFramerate(newValue))
    {
        cfg->Save();
        logger->Info("Framerate setting saved: %d", newValue);
    }
}

static const char* OnFramerateDraw(int newValue, void* data)
{
    newValue = ClampFramerate(newValue);

    if(newValue == 120)
        return "Unlimited";

    snprintf(g_framerateText, sizeof(g_framerateText), "%d FPS", newValue);
    return g_framerateText;
}

DECL_HOOK(EGLBoolean, SwapBuffers, EGLDisplay display, EGLSurface surface)
{
    // VSync is controlled by the Framerate setting now. Disable EGL
    // synchronization so the selected native FPS limit can take effect.
    static EGLSurface configuredSurface = EGL_NO_SURFACE;
    if(configuredSurface != surface)
    {
        if(eglSwapInterval(display, 0) == EGL_TRUE)
        {
            configuredSurface = surface;
            logger->Info("EGL VSync disabled for Framerate control");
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
    logger->SetTag("DrezzBooster");

    g_framerateSetting = cfg->Bind("Framerate", 120, "General");
    if(g_framerateSetting)
        g_framerateSetting->Clamp(20, 120);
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
    g_gtasa = aml->GetLib("libGTASA.so");
    if(!g_gtasa)
    {
        logger->Error("libGTASA.so not found; native Framerate patch unavailable");
    }

    const int currentValue = g_framerateSetting
        ? ClampFramerate(g_framerateSetting->GetInt())
        : 120;

    ApplyNativeFramerate(currentValue);

    ISAUtils* sautils = (ISAUtils*)GetInterface("SAUtils");
    if(!sautils)
    {
        logger->Error("SAUtils interface not found; Framerate setting was not registered");
        return;
    }

    sautils->AddSliderItem(
        SetType_Game,
        "Framerate",
        currentValue,
        20,
        120,
        OnFramerateChanged,
        OnFramerateDraw,
        nullptr
    );

    logger->Info("Framerate slider registered: 20-119 FPS, 120 = Unlimited");
}
