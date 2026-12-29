// Drezz Booster - GTA San Andreas Android (AML)
// SAUtils custom settings tab. Framerate: 20-240 FPS with configurable VSync.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <EGL/egl.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "isautils.h"

MYMODCFGNAME(net.drezz.booster, DrezzBooster, 1.2, Drezz, net.drezz.Booster)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

static ConfigEntry* g_framerate = nullptr;
static ConfigEntry* g_vsync = nullptr;
static ConfigEntry* g_lodScale = nullptr;
static ConfigEntry* g_fixPhysics = nullptr;
static ConfigEntry* g_postFx = nullptr;
static ConfigEntry* g_drawDistance = nullptr;
static ConfigEntry* g_shadowQuality = nullptr;
static ConfigEntry* g_framePacing = nullptr;
static ConfigEntry* g_fpsCounter = nullptr;
static ConfigEntry* g_fastRenderThread = nullptr;
static ConfigEntry* g_reflectionVehicle = nullptr;
static ConfigEntry* g_reflectionDistance = nullptr;
static ConfigEntry* g_shadowMode = nullptr;

static uintptr_t g_gtasa = 0;
static eTypeOfSettings g_boosterTab = SetType_Mods;
static char g_valueText[32] = {0};

static const char* kOnOff[] = {"Off", "On"};
static const char* kPostFx[] = {"Off", "Low", "Medium", "High"};
static const char* kShadowQuality[] = {"Off", "Low", "High"};
static const char* kReflectionVehicle[] = {"Default", "Off (All Vehicle)", "Player Only"};
static const char* kShadowMode[] = {"Default", "Player Only"};

static int ClampValue(int value, int minValue, int maxValue)
{
    if(value < minValue) return minValue;
    if(value > maxValue) return maxValue;
    return value;
}

static int ClampFramerate(int value)
{
    return ClampValue(value, 20, 240);
}

static int ReadFramerateSetting()
{
    if(!g_framerate) return 120;
    const char* value = g_framerate->GetString();
    if(!value || !value[0]) return 120;

    char* end = nullptr;
    long parsed = strtol(value, &end, 10);
    if(end == value || *end != '\0') return 120;
    return ClampFramerate((int)parsed);
}

static void StoreFramerateSetting(int value)
{
    if(!g_framerate) return;
    value = ClampFramerate(value);
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    g_framerate->SetString(text);
}

static bool ApplyNativeFramerate(int value)
{
    if(!g_gtasa)
    {
        logger->Error("Cannot apply Framerate: libGTASA.so is not available");
        return false;
    }

    value = ClampFramerate(value);
    const uint32_t nativeLimit = (uint32_t)value;

#ifdef AML32
    const uintptr_t firstLimit = g_gtasa + 0x5E4978;
    const uintptr_t secondLimit = g_gtasa + 0x5E4990;
    aml->Unprot(firstLimit, sizeof(uint8_t));
    aml->Unprot(secondLimit, sizeof(uint8_t));
    *(volatile uint8_t*)firstLimit = (uint8_t)nativeLimit;
    *(volatile uint8_t*)secondLimit = (uint8_t)nativeLimit;
#else
    // MOV W9, #nativeLimit; same two native frame-limit sites used by
    // the GTA:SA 2.10 implementation this plugin targets.
    const uint32_t instruction = 0x52800009u | (nativeLimit << 5);
    aml->Write32(g_gtasa + 0x70A38C, instruction);
    aml->Write32(g_gtasa + 0x70A458, instruction);
#endif

    logger->Info("Framerate applied: %d FPS", value);
    return true;
}

static void SaveEntry(ConfigEntry* entry, int value, const char* label)
{
    if(!entry) return;
    entry->SetInt(value);
    cfg->Save();
    logger->Info("%s saved: %d", label, value);
}

static void OnFramerateChanged(int oldValue, int newValue, void* data)
{
    newValue = ClampFramerate(newValue);
    if(!g_framerate) return;
    StoreFramerateSetting(newValue);
    if(ApplyNativeFramerate(newValue))
    {
        cfg->Save();
        logger->Info("Framerate setting saved: %d", newValue);
    }
}

static const char* OnFramerateDraw(int value, void* data)
{
    value = ClampFramerate(value);
    snprintf(g_valueText, sizeof(g_valueText), "%d FPS", value);
    return g_valueText;
}

static const char* OnPercentDraw(int value, void* data)
{
    snprintf(g_valueText, sizeof(g_valueText), "%d%%", value);
    return g_valueText;
}

static void OnGenericSettingChanged(int oldValue, int newValue, void* data)
{
    ConfigEntry* entry = (ConfigEntry*)data;
    if(!entry) return;
    SaveEntry(entry, newValue, "Drezz Booster option");
}

DECL_HOOK(EGLBoolean, SwapBuffers, EGLDisplay display, EGLSurface surface)
{
    // Apply the selected VSync mode whenever the surface or setting changes.
    static EGLSurface configuredSurface = EGL_NO_SURFACE;
    static int configuredVSync = -1;
    const int requestedVSync = (g_vsync && g_vsync->GetInt() != 0) ? 1 : 0;
    if(configuredSurface != surface || configuredVSync != requestedVSync)
    {
        if(eglSwapInterval(display, requestedVSync) == EGL_TRUE)
        {
            configuredSurface = surface;
            configuredVSync = requestedVSync;
            logger->Info("EGL VSync %s", requestedVSync ? "enabled" : "disabled");
        }
        else logger->Error("eglSwapInterval(%d) failed", requestedVSync);
    }
    return SwapBuffers(display, surface);
}

static void RegisterBoosterSettings(ISAUtils* sautils)
{
    // Use the built-in GTA SA Display tab icon from mobile.txt, not the
    // generic main-settings/gear icon.
    g_boosterTab = sautils->AddSettingsTab("Drezz Booster", "menu_display");

    sautils->AddSliderItem(g_boosterTab, "Framerate",
        ReadFramerateSetting(),
        20, 240, OnFramerateChanged, OnFramerateDraw, nullptr);

    sautils->AddClickableItem(g_boosterTab, "VSync",
        g_vsync ? g_vsync->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_vsync);

    sautils->AddSliderItem(g_boosterTab, "LOD Scale",
        g_lodScale ? g_lodScale->GetInt() : 100,
        0, 250, OnGenericSettingChanged, OnPercentDraw, g_lodScale);

    sautils->AddClickableItem(g_boosterTab, "Fix Physics High FPS",
        g_fixPhysics ? g_fixPhysics->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_fixPhysics);

    sautils->AddClickableItem(g_boosterTab, "PostFx",
        g_postFx ? g_postFx->GetInt() : 2, 0, 3,
        kPostFx, OnGenericSettingChanged, g_postFx);

    sautils->AddSliderItem(g_boosterTab, "Draw Distance",
        g_drawDistance ? g_drawDistance->GetInt() : 100,
        0, 250, OnGenericSettingChanged, OnPercentDraw, g_drawDistance);

    sautils->AddClickableItem(g_boosterTab, "Shadow Quality",
        g_shadowQuality ? g_shadowQuality->GetInt() : 2, 0, 2,
        kShadowQuality, OnGenericSettingChanged, g_shadowQuality);

    sautils->AddClickableItem(g_boosterTab, "Frame Pacing",
        g_framePacing ? g_framePacing->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_framePacing);

    sautils->AddClickableItem(g_boosterTab, "FPS Counter",
        g_fpsCounter ? g_fpsCounter->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_fpsCounter);

    sautils->AddClickableItem(g_boosterTab, "Fast Render Thread",
        g_fastRenderThread ? g_fastRenderThread->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_fastRenderThread);

    sautils->AddClickableItem(g_boosterTab, "Reflection Vehicle",
        g_reflectionVehicle ? g_reflectionVehicle->GetInt() : 0, 0, 2,
        kReflectionVehicle, OnGenericSettingChanged, g_reflectionVehicle);

    sautils->AddSliderItem(g_boosterTab, "Reflection Distance",
        g_reflectionDistance ? g_reflectionDistance->GetInt() : 0,
        0, 100, OnGenericSettingChanged, OnPercentDraw, g_reflectionDistance);

    sautils->AddClickableItem(g_boosterTab, "Shadow",
        g_shadowMode ? g_shadowMode->GetInt() : 0, 0, 1,
        kShadowMode, OnGenericSettingChanged, g_shadowMode);


    logger->Info("Drezz Booster tab registered with all planned settings");
}

ON_MOD_LOAD()
{
    logger->SetTag("DrezzBooster");

    g_framerate = cfg->Bind("Framerate", "120", "General");
    g_vsync = cfg->Bind("VSync", 0, "General");
    // Migrate older "unlimited" values to a real numeric FPS cap.
    StoreFramerateSetting(ReadFramerateSetting());
    g_lodScale = cfg->Bind("LODScale", 100, "General");
    g_fixPhysics = cfg->Bind("FixPhysicsHighFPS", 0, "General");
    g_postFx = cfg->Bind("PostFx", 2, "General");
    g_drawDistance = cfg->Bind("DrawDistance", 100, "General");
    g_shadowQuality = cfg->Bind("ShadowQuality", 2, "General");
    g_framePacing = cfg->Bind("FramePacing", 0, "General");
    g_fpsCounter = cfg->Bind("FPSCounter", 0, "General");
    g_fastRenderThread = cfg->Bind("FastRenderThread", 0, "General");
    g_reflectionVehicle = cfg->Bind("ReflectionVehicle", 0, "General");
    g_reflectionDistance = cfg->Bind("ReflectionDistance", 0, "General");
    g_shadowMode = cfg->Bind("ShadowMode", 0, "General");

    if(g_vsync) g_vsync->Clamp(0, 1);
    if(g_lodScale) g_lodScale->Clamp(0, 250);
    if(g_fixPhysics) g_fixPhysics->Clamp(0, 1);
    if(g_postFx) g_postFx->Clamp(0, 3);
    if(g_drawDistance) g_drawDistance->Clamp(0, 250);
    if(g_shadowQuality) g_shadowQuality->Clamp(0, 2);
    if(g_framePacing) g_framePacing->Clamp(0, 1);
    if(g_fpsCounter) g_fpsCounter->Clamp(0, 1);
    if(g_fastRenderThread) g_fastRenderThread->Clamp(0, 1);
    if(g_reflectionVehicle) g_reflectionVehicle->Clamp(0, 2);
    if(g_reflectionDistance) g_reflectionDistance->Clamp(0, 100);
    if(g_shadowMode) g_shadowMode->Clamp(0, 1);
    cfg->Save();

    void* eglHandle = dlopen("libEGL.so", RTLD_NOW);
    void* swapBuffers = eglHandle ? dlsym(eglHandle, "eglSwapBuffers") : nullptr;
    if(swapBuffers) HOOK(SwapBuffers, swapBuffers);
    else logger->Error("eglSwapBuffers symbol not found");
}

ON_ALL_MODS_LOAD()
{
    g_gtasa = aml->GetLib("libGTASA.so");
    if(!g_gtasa) logger->Error("libGTASA.so not found; native Framerate patch unavailable");

    ApplyNativeFramerate(ReadFramerateSetting());

    ISAUtils* sautils = (ISAUtils*)GetInterface("SAUtils");
    if(!sautils)
    {
        logger->Error("SAUtils interface not found; Drezz Booster tab unavailable");
        return;
    }

    RegisterBoosterSettings(sautils);
}
