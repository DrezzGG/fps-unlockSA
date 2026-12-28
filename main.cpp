// UnlockFPS - GTA SA Android (AML + AML PSDK)
// Target: 2.00 32-bit dan 2.10 64-bit. Tanpa offset: simbol game + hook EGL.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <aml-psdk/game_sa/base/Timer.h>

#include <EGL/egl.h>
#include <dlfcn.h>
#include <time.h>

MYMODCFG(net.unlockfps.sa, UnlockFPS, 1.0, NamaKamu)
NEEDGAME(com.rockstargames.gtasa)

// 4 anggota pertama RsGlobal. Pointer di depan membuatnya pas di 32 dan 64-bit.
struct RsGlobalHead
{
    const char* appName;
    int maximumWidth;
    int maximumHeight;
    int maxFPS;
};

static RsGlobalHead* pRsGlobal = nullptr;
static int  nMaxFPS  = 999;
static bool bNoVSync = true;

// 1) Limiter bawaan game
DECL_HOOKv(CTimer__Update)
{
    if(pRsGlobal)
    {
        int cur = pRsGlobal->maxFPS;
        if(cur > 0 && cur <= 1000 && cur != nMaxFPS)
        {
            static int nLog = 0;
            if(nLog < 5) { ++nLog; logger->Info("maxFPS %d -> %d", cur, nMaxFPS); }
            pRsGlobal->maxFPS = nMaxFPS;
        }
    }
    CTimer__Update();
}

// 2) VSync: penyebab FPS terkunci sesuai Hz layar
DECL_HOOK(EGLBoolean, SwapBuffers, EGLDisplay dpy, EGLSurface surface)
{
    static EGLSurface applied = EGL_NO_SURFACE;
    static double start = 0.0;
    static int frames = 0;

    if(bNoVSync && applied != surface && eglSwapInterval(dpy, 0) == EGL_TRUE)
        applied = surface;

    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double t = ts.tv_sec + ts.tv_nsec / 1e9;
    ++frames;
    if(t - start >= 5.0)
    {
        if(start > 0.0) logger->Info("FPS: %.1f", frames / (t - start));
        start = t;
        frames = 0;
        applied = EGL_NO_SURFACE; // pasang ulang tiap 5 detik
    }
    return SwapBuffers(dpy, surface);
}

ON_MOD_LOAD()
{
    logger->SetTag("UnlockFPS");

    nMaxFPS  = cfg->GetInt("MaxFPS", 999, "Settings");
    bNoVSync = cfg->GetBool("DisableVSync", true, "Settings");
    cfg->Save();
    if(nMaxFPS < 30)   nMaxFPS = 30;
    if(nMaxFPS > 1000) nMaxFPS = 1000;

    void* hGTASA = aml->GetLibHandle("libGTASA.so");
    if(hGTASA) pRsGlobal = (RsGlobalHead*)aml->GetSym(hGTASA, "RsGlobal");
    if(!pRsGlobal) logger->Error("RsGlobal tidak ditemukan");

    HOOK(CTimer__Update, CTimer::Update);

    void* hEGL  = dlopen("libEGL.so", RTLD_NOW);
    void* pSwap = hEGL ? dlsym(hEGL, "eglSwapBuffers") : nullptr;
    if(pSwap)
    {
        HOOK(SwapBuffers, pSwap);
    }
    else
    {
        logger->Error("eglSwapBuffers tidak ditemukan");
    }
}
