# fps-unlockSA

A minimal AML plugin for GTA San Andreas Android that disables EGL VSync.

## Scope

- Hooks `eglSwapBuffers`.
- Calls `eglSwapInterval(display, 0)` to request VSync off.
- Reapplies the setting when the EGL surface changes.
- Supports `armeabi-v7a` and `arm64-v8a`.

This project does **not** change GTA SA's internal FPS limiter, `CTimer`, or `RsGlobal`. Actual FPS depends on the device, GPU, game workload, and Android graphics driver.

## Configuration

```ini
[Settings]
DisableVSync=1
```

## Build

GitHub Actions builds both ABIs on pushes to `main` and manual workflow dispatch. The resulting shared libraries are uploaded as workflow artifacts.
