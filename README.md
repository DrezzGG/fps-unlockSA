# VSyinc Limiter

A lightweight AML plugin for GTA San Andreas Android. It switches EGL VSync on or off; it does not patch GTA SA's internal FPS limiter.

## Features

- Turns EGL VSync off for an uncapped frame rate (VSyinc=0).
- Can restore the normal EGL VSync interval (VSyinc=1).
- The setting is available in GTA SA's built-in **Settings > Game** tab through SAUtils.
- The selected value is saved to net.drezz.VSyincLimiter.ini.
- No separate built-in mod menu is added.
- Supports 32-bit ARM and 64-bit ARM.

## Plugin files

| ABI | Plugin filename |
|---|---|
| armeabi-v7a | libVSyinc32.so |
| arm64-v8a | libVSyinc64.so |

## Configuration

Configuration filename: net.drezz.VSyincLimiter.ini

```ini
; VSyinc Limiter configuration
; Author: Drezz
; Credits: RusJJ, GitHub

[General]
VSyinc=0
; 1= On (fps limit hz)
; 0= VSynic Limiter Off (limit fps unlock)
```

The Game tab entry is registered through the SAUtils interface. AML and SAUtils (v1.4 or newer) are required.

## Credits

- Author: Drezz
- Credits: RusJJ, GitHub

## Notes

Disabling VSync removes the VSync-based frame-rate ceiling; it does not guarantee a particular FPS. Actual performance still depends on the device, GPU, game workload, and graphics driver. The plugin does not change CTimer, RsGlobal, or GTA SA's internal FPS cap.

## Build

GitHub Actions builds both ABIs. Successful runs publish separate artifacts for armeabi-v7a and arm64-v8a.
