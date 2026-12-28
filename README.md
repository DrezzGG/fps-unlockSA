# VSyinc Limiter

A lightweight AML plugin for GTA San Andreas Android. It switches EGL VSync on or off; it does not patch GTA SA's internal FPS limiter.

## Features

- Turns EGL VSync off for an uncapped frame rate (VSyinc=0).
- Can restore the normal EGL VSync interval (VSyinc=1).
- Applies the selected interval again when the EGL surface or setting changes.
- No separate built-in mod menu is added.
- Supports 32-bit ARM and 64-bit ARM.

## Plugin files

| ABI | Plugin filename |
|---|---|
| armeabi-v7a | libVSyinc32.so |
| arm64-v8a | libVSyinc64.so |

## Configuration

The plugin uses the configuration file net.drezz.VSyincLimiter.ini.

Default configuration:

```ini
[General]
VSyinc=0
; 1= On (fps limit hz)
; 0= VSynic Limiter Off (limit fps unlock)
```

The VSyinc option is registered through AML configuration binding for the SAUtils Mods settings. No separate built-in settings menu is added.

## Credits

- Author: Drezz
- Credit: RusJJ, GitHub

## Notes

Disabling VSync removes the VSync-based frame-rate ceiling; it does not guarantee a particular FPS. Actual performance still depends on the device, GPU, game workload, and graphics driver. The plugin does not change CTimer, RsGlobal, or GTA SA's internal FPS cap.

## Build

GitHub Actions builds both ABIs. Successful runs publish separate artifacts for armeabi-v7a and arm64-v8a.
