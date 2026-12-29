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
#include <stdarg.h>

#include "isautils.h"
#include "config_validation.h"

MYMODCFGNAME(net.drezz.booster, DrezzBooster, 1.2, Drezz, net.drezz.Booster)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

static ConfigEntry* g_framerate = nullptr;
static ConfigEntry* g_vsync = nullptr;
static ConfigEntry* g_lodDistance = nullptr;
static ConfigEntry* g_fixPhysics = nullptr;
static ConfigEntry* g_postFx = nullptr;
static ConfigEntry* g_drawDistance = nullptr;
static ConfigEntry* g_shadowQuality = nullptr;
static ConfigEntry* g_framePacing = nullptr;
static ConfigEntry* g_fastRenderThread = nullptr;
static ConfigEntry* g_reflectionVehicle = nullptr;
static ConfigEntry* g_reflectionDistance = nullptr;
static ConfigEntry* g_shadowMode = nullptr;
static ConfigEntry* g_shadowPixelScale = nullptr;

static uintptr_t g_gtasa = 0;
static eTypeOfSettings g_boosterTab = SetType_Mods;
static char g_valueText[32] = {0};

static ISAUtils* g_sautils = nullptr;

// Native GTA:SA renderer globals resolved by exported C++ symbols.
// Never use hard-coded PC offsets for the Android game library.
static float* g_nativeLodDistScale = nullptr;
static float* g_nativeFarClipPlane = nullptr;
static float* g_nativeDrawLodDistance = nullptr;

static FILE* g_boosterLogFile = nullptr;
static void BoosterLog(const char* format, ...);

static void OpenBoosterLog()
{
    // Match Ginput's log location: AML's Android data path points to the
    // game's files directory (for example, com.rockstargamez.gtasa/files).
    const char* gameDirectory = aml ? aml->GetAndroidDataPath() : nullptr;
    if(!gameDirectory || !gameDirectory[0])
    {
        if(logger) logger->Error("AML did not provide the GTA SA game directory");
        return;
    }

    char logPath[512];
    int pathLength = snprintf(logPath, sizeof(logPath),
                              "%sdrezz-booster.log", gameDirectory);
    if(pathLength <= 0 || (size_t)pathLength >= sizeof(logPath))
    {
        if(logger) logger->Error("GTA SA game directory path is invalid or too long");
        return;
    }

    g_boosterLogFile = fopen(logPath, "w");
    if(g_boosterLogFile)
    {
        fprintf(g_boosterLogFile, "Drezz Booster diagnostic log\\n");
        fflush(g_boosterLogFile);
        if(logger) logger->Info("Diagnostic log opened in game directory");
    }
    else if(logger)
        logger->Error("Could not create drezz-booster.log in AML game directory");
}

static void BoosterLog(const char* format, ...)
{
    char message[768];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    if(g_boosterLogFile)
    {
        fprintf(g_boosterLogFile, "%s\n", message);
        fflush(g_boosterLogFile);
    }
    if(logger) logger->Info("%s", message);
}

using RwCameraSetFarClipPlaneFn = void* (*)(void*, float);
using CameraCreateFn = void* (*)(uintptr_t, uintptr_t, int);
static RwCameraSetFarClipPlaneFn g_originalRwCameraSetFarClipPlane = nullptr;
static CameraCreateFn g_originalCameraCreate = nullptr;
static void* g_mainCamera = nullptr;

// CShadowCamera::Create(int) allocates its shadow texture through
// RwRasterCreate. Intercept only that scoped allocation so unrelated textures
// retain their original dimensions.
using ShadowCameraCreateFn = void* (*)(void*, int);
using RwRasterCreateFn = void* (*)(int, int, int, int);
static ShadowCameraCreateFn g_originalShadowCameraCreate = nullptr;
static RwRasterCreateFn g_originalRwRasterCreate = nullptr;
static bool g_insideShadowCameraCreate = false;

static float GetDesiredFarClipPlane()
{
    int percent = g_drawDistance ? g_drawDistance->GetInt() : 0;
    if(percent < 0) percent = 0;
    if(percent > 500) percent = 500;
    float distance = 30000.0f * ((float)percent / 100.0f);
    return distance < 1000.0f ? 1000.0f : distance;
}

static void* HookRwCameraSetFarClipPlane(void* camera, float farClip)
{
    if(camera && camera == g_mainCamera)
        farClip = GetDesiredFarClipPlane();
    return g_originalRwCameraSetFarClipPlane
        ? g_originalRwCameraSetFarClipPlane(camera, farClip) : nullptr;
}

static void* HookCameraCreate(uintptr_t a1, uintptr_t a2, int a3)
{
    if(!g_originalCameraCreate) return nullptr;
    g_mainCamera = g_originalCameraCreate(a1, a2, a3);
    if(g_mainCamera && g_originalRwCameraSetFarClipPlane)
        g_originalRwCameraSetFarClipPlane(g_mainCamera, GetDesiredFarClipPlane());
    return g_mainCamera;
}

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

    int parsed = 0;
    if(!booster::ParseIntStrict(value, parsed)) return 120;
    return ClampFramerate(parsed);
}

static void StoreFramerateSetting(int value)
{
    if(!g_framerate) return;
    value = ClampFramerate(value);
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    g_framerate->SetString(text);
}

// ConfigEntry::Clamp() updates its cached numeric fields but does not write
// the normalized value back through ConfigEntry::SetString(). Normalize the
// serialized value explicitly so invalid settings stay fixed after restart.
static void NormalizeIntSetting(ConfigEntry* entry, int defaultValue,
                                int minValue, int maxValue, const char* name)
{
    if(!entry) return;

    int value = defaultValue;
    if(!booster::ParseIntStrict(entry->GetString(), value))
        value = defaultValue;

    value = booster::ClampInt(value, minValue, maxValue);

    char normalized[16];
    snprintf(normalized, sizeof(normalized), "%d", value);
    if(strcmp(entry->GetString(), normalized) != 0)
    {
        entry->SetString(normalized);
        logger->Info("Normalized config %s=%s", name, normalized);
    }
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

static bool ApplyNativeLodDistance(int percent)
{
    if(!g_nativeLodDistScale)
    {
        logger->Error("LOD Distance not applied: CRenderer::ms_lodDistScale symbol unavailable");
        return false;
    }

    percent = ClampValue(percent, 50, 150);
    // GTA SA's native default is 1.2 at 100%.
    *g_nativeLodDistScale = 1.2f * ((float)percent / 100.0f);
    logger->Info("Native LOD Distance applied: %d%% (CRenderer scale %.2f)",
                 percent, *g_nativeLodDistScale);
    return true;
}

static bool ApplyDrawDistance(int percent)
{
    percent = ClampValue(percent, 0, 500);
    const float scale = (float)percent / 100.0f;
    bool applied = false;

    // Draw Distance owns camera horizon/far-clip controls. Native CRenderer
    // LOD scaling is controlled separately by the LOD Distance slider.
    if(g_nativeFarClipPlane)
    {
        *g_nativeFarClipPlane = GetDesiredFarClipPlane();
        applied = true;
    }
    if(g_mainCamera && g_originalRwCameraSetFarClipPlane)
        g_originalRwCameraSetFarClipPlane(g_mainCamera, GetDesiredFarClipPlane());
    if(g_nativeDrawLodDistance)
    {
        float distance = 30000.0f * scale;
        if(distance < 1000.0f) distance = 1000.0f;
        *g_nativeDrawLodDistance = distance;
        applied = true;
    }

    if(applied)
        logger->Info("Draw Distance applied: %d%% (scale %.2f)", percent, scale);
    else
        logger->Error("Draw Distance not applied: renderer symbols unavailable");
    return applied;
}

static void OnDrawDistanceChanged(int oldValue, int newValue, void* data)
{
    (void)oldValue;
    (void)data;
    newValue = ClampValue(newValue, 0, 500);
    if(!g_drawDistance) return;
    g_drawDistance->SetInt(newValue);
    if(ApplyDrawDistance(newValue))
    {
        cfg->Save();
        logger->Info("Draw Distance setting saved: %d%%", newValue);
    }
}

static void OnLodDistanceChanged(int oldValue, int newValue, void* data)
{
    (void)oldValue;
    (void)data;
    newValue = ClampValue(newValue, 50, 150);
    if(!g_lodDistance) return;
    g_lodDistance->SetInt(newValue);
    cfg->Save();
    ApplyNativeLodDistance(newValue);
}


static int GetShadowPixelScale()
{
    return g_shadowPixelScale ? ClampValue(g_shadowPixelScale->GetInt(), 0, 100) : 100;
}

static void* HookRwRasterCreate(int width, int height, int depth, int flags)
{
    if(g_insideShadowCameraCreate && width >= 64 && height >= 64)
    {
        const int percent = GetShadowPixelScale();
        const int scaledWidth = booster::ScaleShadowDimension(width, percent);
        const int scaledHeight = booster::ScaleShadowDimension(height, percent);
        if(scaledWidth != width || scaledHeight != height)
        {
            BoosterLog("Native shadow raster: %d%% (%dx%d -> %dx%d)",
                       percent, width, height, scaledWidth, scaledHeight);
        }
        width = scaledWidth;
        height = scaledHeight;
    }

    return g_originalRwRasterCreate
        ? g_originalRwRasterCreate(width, height, depth, flags) : nullptr;
}

static void* HookShadowCameraCreate(void* shadowCamera, int resolutionPower)
{
    if(!g_originalShadowCameraCreate) return nullptr;

    const bool wasCreatingShadowCamera = g_insideShadowCameraCreate;
    g_insideShadowCameraCreate = true;
    void* result = g_originalShadowCameraCreate(shadowCamera, resolutionPower);
    g_insideShadowCameraCreate = wasCreatingShadowCamera;

    BoosterLog("CShadowCamera::Create invoked (scale=%d%%, result=%s)",
               GetShadowPixelScale(), result ? "OK" : "NULL");
    return result;
}

static void OnShadowPixelScaleChanged(int oldValue, int newValue, void* data)
{
    (void)oldValue;
    (void)data;
    newValue = ClampValue(newValue, 0, 100);
    if(!g_shadowPixelScale) return;

    g_shadowPixelScale->SetInt(newValue);
    cfg->Save();
    BoosterLog("Shadow Pixel Scale saved: %d%%; applies to shadow rasters created after this setting is loaded",
               newValue);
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

    sautils->AddSliderItem(g_boosterTab, "LOD Distance",
        g_lodDistance ? g_lodDistance->GetInt() : 100,
        50, 150, OnLodDistanceChanged, OnPercentDraw, nullptr);

    sautils->AddClickableItem(g_boosterTab, "Fix Physics High FPS",
        g_fixPhysics ? g_fixPhysics->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_fixPhysics);

    sautils->AddClickableItem(g_boosterTab, "PostFx",
        g_postFx ? g_postFx->GetInt() : 2, 0, 3,
        kPostFx, OnGenericSettingChanged, g_postFx);

    sautils->AddSliderItem(g_boosterTab, "Draw Distance",
        g_drawDistance ? g_drawDistance->GetInt() : 0,
        0, 500, OnDrawDistanceChanged, OnPercentDraw, nullptr);

    sautils->AddClickableItem(g_boosterTab, "Shadow Quality",
        g_shadowQuality ? g_shadowQuality->GetInt() : 2, 0, 2,
        kShadowQuality, OnGenericSettingChanged, g_shadowQuality);

    sautils->AddSliderItem(g_boosterTab, "Shadow Pixel Scale",
        g_shadowPixelScale ? g_shadowPixelScale->GetInt() : 100,
        0, 100, OnShadowPixelScaleChanged, OnPercentDraw, nullptr);

    sautils->AddClickableItem(g_boosterTab, "Frame Pacing",
        g_framePacing ? g_framePacing->GetInt() : 0, 0, 1,
        kOnOff, OnGenericSettingChanged, g_framePacing);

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
    OpenBoosterLog();
    logger->SetTag("DrezzBooster");
    BoosterLog("Drezz Booster started; diagnostic logging initialized");

    g_framerate = cfg->Bind("Framerate", "120", "General");
    g_vsync = cfg->Bind("VSync", 0, "General");
    // Migrate older "unlimited" values to a real numeric FPS cap.
    StoreFramerateSetting(ReadFramerateSetting());
    g_lodDistance = cfg->Bind("LODDistance", 100, "General");
    g_fixPhysics = cfg->Bind("FixPhysicsHighFPS", 0, "General");
    g_postFx = cfg->Bind("PostFx", 2, "General");
    g_drawDistance = cfg->Bind("DrawDistance", 0, "General");
    g_shadowQuality = cfg->Bind("ShadowQuality", 2, "General");
    g_framePacing = cfg->Bind("FramePacing", 0, "General");
    g_fastRenderThread = cfg->Bind("FastRenderThread", 0, "General");
    g_reflectionVehicle = cfg->Bind("ReflectionVehicle", 0, "General");
    g_reflectionDistance = cfg->Bind("ReflectionDistance", 0, "General");
    g_shadowMode = cfg->Bind("ShadowMode", 0, "General");
    g_shadowPixelScale = cfg->Bind("ShadowPixelScale", 100, "General");

    NormalizeIntSetting(g_vsync, 0, 0, 1, "VSync");
    NormalizeIntSetting(g_lodDistance, 100, 50, 150, "LODDistance");
    NormalizeIntSetting(g_fixPhysics, 0, 0, 1, "FixPhysicsHighFPS");
    NormalizeIntSetting(g_postFx, 2, 0, 3, "PostFx");
    NormalizeIntSetting(g_drawDistance, 0, 0, 500, "DrawDistance");
    NormalizeIntSetting(g_shadowQuality, 2, 0, 2, "ShadowQuality");
    NormalizeIntSetting(g_framePacing, 0, 0, 1, "FramePacing");
    NormalizeIntSetting(g_fastRenderThread, 0, 0, 1, "FastRenderThread");
    NormalizeIntSetting(g_reflectionVehicle, 0, 0, 2, "ReflectionVehicle");
    NormalizeIntSetting(g_reflectionDistance, 0, 0, 100, "ReflectionDistance");
    NormalizeIntSetting(g_shadowMode, 0, 0, 1, "ShadowMode");
    NormalizeIntSetting(g_shadowPixelScale, 100, 0, 100, "ShadowPixelScale");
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

    void* gtasaHandle = aml->GetLibHandle("libGTASA.so");
    if(gtasaHandle)
    {
        g_nativeLodDistScale = (float*)aml->GetSym(gtasaHandle, "_ZN9CRenderer15ms_lodDistScaleE");
        g_nativeFarClipPlane = (float*)aml->GetSym(gtasaHandle, "_ZN9CRenderer16ms_fFarClipPlaneE");
        g_nativeDrawLodDistance = (float*)aml->GetSym(gtasaHandle, "_ZN5CDraw15ms_fLODDistanceE");

        const uintptr_t rwRasterCreate = aml->GetSym(gtasaHandle, "_Z14RwRasterCreateiiii");
        if(rwRasterCreate && aml->Hook((void*)rwRasterCreate,
                (void*)HookRwRasterCreate, (void**)&g_originalRwRasterCreate))
            BoosterLog("RwRasterCreate hook installed for scoped shadow raster sizing");
        else
            BoosterLog("RwRasterCreate hook unavailable; native Shadow Pixel Scale disabled");

        const uintptr_t shadowCameraCreate = aml->GetSym(gtasaHandle, "_ZN13CShadowCamera6CreateEi");
        if(g_originalRwRasterCreate && shadowCameraCreate &&
           aml->Hook((void*)shadowCameraCreate, (void*)HookShadowCameraCreate,
                     (void**)&g_originalShadowCameraCreate))
            BoosterLog("CShadowCamera::Create hook installed; native shadow raster scaling active");
        else
            BoosterLog("Native Shadow Pixel Scale unavailable: required raster/camera hook missing");

#ifdef AML32
        const uintptr_t rwFarClipPlt = g_gtasa + 0x6740CC;
        const uintptr_t cameraCreatePlt = g_gtasa + 0x675174;
        if(aml->HookPLT((void*)rwFarClipPlt, (void*)HookRwCameraSetFarClipPlane,
                        (void**)&g_originalRwCameraSetFarClipPlane))
            logger->Info("RwCameraSetFarClipPlane hook installed (ARM32)");
        else logger->Error("RwCameraSetFarClipPlane hook failed (ARM32)");
        if(aml->HookPLT((void*)cameraCreatePlt, (void*)HookCameraCreate,
                        (void**)&g_originalCameraCreate))
            logger->Info("CameraCreate hook installed (ARM32)");
        else logger->Error("CameraCreate hook failed (ARM32)");
#else
        const uintptr_t rwFarClip = aml->GetSym(gtasaHandle, "_Z23RwCameraSetFarClipPlaneP8RwCameraf");
        const uintptr_t cameraCreate = aml->GetSym(gtasaHandle, "_Z12CameraCreateiii");
        if(rwFarClip && aml->Hook((void*)rwFarClip, (void*)HookRwCameraSetFarClipPlane,
                                  (void**)&g_originalRwCameraSetFarClipPlane))
            logger->Info("RwCameraSetFarClipPlane hook installed (ARM64)");
        else logger->Error("RwCameraSetFarClipPlane hook failed (ARM64)");
        if(cameraCreate && aml->Hook((void*)cameraCreate, (void*)HookCameraCreate,
                                     (void**)&g_originalCameraCreate))
            logger->Info("CameraCreate hook installed (ARM64)");
        else logger->Error("CameraCreate hook failed (ARM64)");
#endif
    }

    BoosterLog("Renderer symbols: lod=%s farClip=%s drawLod=%s",
        g_nativeLodDistScale ? "OK" : "missing",
        g_nativeFarClipPlane ? "OK" : "missing",
        g_nativeDrawLodDistance ? "OK" : "missing");

    ApplyNativeLodDistance(g_lodDistance ? g_lodDistance->GetInt() : 100);
    ApplyDrawDistance(g_drawDistance ? g_drawDistance->GetInt() : 0);

    ISAUtils* sautils = (ISAUtils*)GetInterface("SAUtils");
    if(!sautils)
    {
        logger->Error("SAUtils interface not found; Drezz Booster tab unavailable");
        return;
    }

    g_sautils = sautils;
    RegisterBoosterSettings(sautils);
}
