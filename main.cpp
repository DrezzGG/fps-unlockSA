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
#include "config_validation.h"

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
static void* g_gtasaHandle = nullptr;
static eTypeOfSettings g_boosterTab = SetType_Mods;
static char g_valueText[32] = {0};

static ISAUtils* g_sautils = nullptr;

// Minimal RenderWare font bindings resolved from libGTASA at runtime.
// Keep the plugin independent from a vendored game SDK.
struct BoosterRGBA
{
    uint8_t r, g, b, a;
};

using FontSetStyleFn = void (*)(uint8_t);
using FontSetScaleFn = void (*)(float);
using FontSetColorFn = void (*)(BoosterRGBA);
using FontSetOrientationFn = void (*)(uint8_t);
using FontSetProportionalFn = void (*)(uint8_t);
using FontSetBackgroundFn = void (*)(uint8_t, uint8_t);
using FontSetWrapXFn = void (*)(float);
using FontSetEdgeFn = void (*)(int8_t);
using FontPrintStringFn = void (*)(float, float, uint16_t*);
using FontRenderBufferFn = void (*)();

static FontSetStyleFn g_fontSetStyle = nullptr;
static FontSetScaleFn g_fontSetScale = nullptr;
static FontSetColorFn g_fontSetColor = nullptr;
static FontSetOrientationFn g_fontSetOrientation = nullptr;
static FontSetProportionalFn g_fontSetProportional = nullptr;
static FontSetBackgroundFn g_fontSetBackground = nullptr;
static FontSetWrapXFn g_fontSetWrapX = nullptr;
static FontSetEdgeFn g_fontSetEdge = nullptr;
static FontPrintStringFn g_fontPrintString = nullptr;
static FontRenderBufferFn g_fontRenderBuffer = nullptr;
static bool g_fpsFontReady = false;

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

// Resolve the GTA mobile font API once; never look up symbols in the render loop.
static void ResolveFPSCounterFont()
{
    if(!g_gtasa || !g_gtasaHandle || !aml)
    {
        logger->Error("FPS Counter font unavailable: libGTASA or AML interface missing");
        return;
    }

    g_fontSetStyle = (FontSetStyleFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont12SetFontStyleEh");
    g_fontSetScale = (FontSetScaleFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont8SetScaleEf");
    g_fontSetColor = (FontSetColorFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont8SetColorE5CRGBA");
    g_fontSetOrientation = (FontSetOrientationFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont14SetOrientationEh");
    g_fontSetProportional = (FontSetProportionalFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont15SetProportionalEh");
    g_fontSetBackground = (FontSetBackgroundFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont13SetBackgroundEhh");
    g_fontSetWrapX = (FontSetWrapXFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont8SetWrapxEf");
    g_fontSetEdge = (FontSetEdgeFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont7SetEdgeEa");
    g_fontPrintString = (FontPrintStringFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont11PrintStringEffPt");
    g_fontRenderBuffer = (FontRenderBufferFn)aml->GetSym(g_gtasaHandle, "_ZN5CFont16RenderFontBufferEv");

    // Only the five core calls are required to print text. The remaining
    // CFont state setters are optional and must not disable the whole counter.
    g_fpsFontReady = g_fontSetStyle && g_fontSetScale && g_fontSetColor &&
        g_fontPrintString && g_fontRenderBuffer;

    logger->Info("FPS font symbols: style=%d scale=%d color=%d align=%d proportional=%d background=%d wrap=%d edge=%d print=%d render=%d",
        g_fontSetStyle != nullptr, g_fontSetScale != nullptr, g_fontSetColor != nullptr,
        g_fontSetOrientation != nullptr, g_fontSetProportional != nullptr,
        g_fontSetBackground != nullptr, g_fontSetWrapX != nullptr,
        g_fontSetEdge != nullptr, g_fontPrintString != nullptr,
        g_fontRenderBuffer != nullptr);

    if(g_fpsFontReady)
        logger->Info("FPS Counter core font symbols resolved");
    else
        logger->Error("FPS Counter unavailable: required CFont core symbol missing");
}

// Called after the game's effects render. Draw before HUD so the counter stays
// behind native HUD elements instead of covering important game indicators.
static void DrawFPSCounter(void* data)
{
    static bool callbackLogged = false;
    if(!callbackLogged)
    {
        logger->Info("FPS Counter render callback reached: enabled=%d fontReady=%d sautils=%d",
            g_fpsCounter ? g_fpsCounter->GetInt() : -1,
            g_fpsFontReady ? 1 : 0,
            g_sautils ? 1 : 0);
        callbackLogged = true;
    }

    if(!g_fpsCounter || g_fpsCounter->GetInt() == 0 ||
       !g_sautils || !g_fpsFontReady)
        return;

    const float fps = g_sautils->GetCurrentFPS();
    if(!(fps >= 0.0f && fps <= 999.9f))
        return;

    char label[24];
    snprintf(label, sizeof(label), "FPS: %.1f", fps);

    uint16_t text[24] = {0};
    size_t i = 0;
    for(; i < sizeof(text) / sizeof(text[0]) - 1 && label[i] != '\0'; ++i)
        text[i] = (uint8_t)label[i];

    const BoosterRGBA white = {255, 255, 255, 255};
    g_fontSetStyle(1);              // FO_FONT_STYLE_STANDARD
    g_fontSetScale(0.65f);
    g_fontSetColor(white);
    if(g_fontSetOrientation) g_fontSetOrientation(1); // ALIGN_LEFT
    if(g_fontSetProportional) g_fontSetProportional(1);
    if(g_fontSetBackground) g_fontSetBackground(0, 0);
    if(g_fontSetWrapX) g_fontSetWrapX(640.0f);
    if(g_fontSetEdge) g_fontSetEdge(1);
    g_fontPrintString(10.0f, 10.0f, text);
    g_fontRenderBuffer();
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

    NormalizeIntSetting(g_vsync, 0, 0, 1, "VSync");
    NormalizeIntSetting(g_lodScale, 100, 0, 250, "LODScale");
    NormalizeIntSetting(g_fixPhysics, 0, 0, 1, "FixPhysicsHighFPS");
    NormalizeIntSetting(g_postFx, 2, 0, 3, "PostFx");
    NormalizeIntSetting(g_drawDistance, 100, 0, 250, "DrawDistance");
    NormalizeIntSetting(g_shadowQuality, 2, 0, 2, "ShadowQuality");
    NormalizeIntSetting(g_framePacing, 0, 0, 1, "FramePacing");
    NormalizeIntSetting(g_fpsCounter, 0, 0, 1, "FPSCounter");
    NormalizeIntSetting(g_fastRenderThread, 0, 0, 1, "FastRenderThread");
    NormalizeIntSetting(g_reflectionVehicle, 0, 0, 2, "ReflectionVehicle");
    NormalizeIntSetting(g_reflectionDistance, 0, 0, 100, "ReflectionDistance");
    NormalizeIntSetting(g_shadowMode, 0, 0, 1, "ShadowMode");
    cfg->Save();

    void* eglHandle = dlopen("libEGL.so", RTLD_NOW);
    void* swapBuffers = eglHandle ? dlsym(eglHandle, "eglSwapBuffers") : nullptr;
    if(swapBuffers) HOOK(SwapBuffers, swapBuffers);
    else logger->Error("eglSwapBuffers symbol not found");
}

ON_ALL_MODS_LOAD()
{
    g_gtasa = aml->GetLib("libGTASA.so");
    g_gtasaHandle = aml->GetLibHandle("libGTASA.so");
    if(!g_gtasa) logger->Error("libGTASA.so not found; native Framerate patch unavailable");
    if(!g_gtasaHandle) logger->Error("libGTASA handle not found; FPS Counter font symbols unavailable");

    ApplyNativeFramerate(ReadFramerateSetting());

    ISAUtils* sautils = (ISAUtils*)GetInterface("SAUtils");
    if(!sautils)
    {
        logger->Error("SAUtils interface not found; Drezz Booster tab unavailable");
        return;
    }

    g_sautils = sautils;
    ResolveFPSCounterFont();
    sautils->AddOnRenderListener(ROfType_Effects, DrawFPSCounter);
    logger->Info("FPS Counter render callback registered");

    RegisterBoosterSettings(sautils);
}
