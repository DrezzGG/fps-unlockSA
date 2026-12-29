# Drezz Booster

A lightweight Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas (Android)**. It adds one **Framerate** slider to **Settings → Game** through SAUtils and controls both the game's native frame limit and EGL VSync.

## Framerate setting

The SAUtils slider has this range:

- **20–119** — applies the selected FPS limit.
- **120** — displays **Unlimited** and writes `0` to the game's native frame-limit sites. It does **not** mean 120 FPS.

EGL VSync is disabled while this setting is active so the selected native limit is not additionally constrained by display synchronization.

## Requirements

- **Grand Theft Auto: San Andreas for Android** with a compatible AML setup.
- **Android Mod Loader (AML) 1.2 or newer.**
- **SAUtils 1.4 or newer** — required for the in-game Framerate slider.

Links:
- [SAUtils — GitHub](https://github.com/AndroidModLoader/SAUtils)
- [SAUtils releases](https://github.com/AndroidModLoader/SAUtils/releases)

GTA:SA More Settings is no longer required for this plugin's Framerate control. If More Settings is also installed, avoid changing its separate **FPS Limit** setting because it writes to the same native frame-limit locations.

## Installation

1. Install AML 1.2 or newer for your GTA SA Android installation.
2. Install SAUtils 1.4 or newer.
3. Download the correct build for your device architecture:
   - **32-bit ARM:** `libVSyinc32.so`
   - **64-bit ARM:** `libVSyinc64.so`
4. Place the plugin file in your GTA SA AML `mods` folder.
5. Launch the game, then open **Settings → Game → Framerate**.

Use only the binary matching your game's ABI. Do not install both variants together.

## Configuration

Configuration filename: `net.drezz.VSyincLimiter.ini`

    ; Drezz Booster configuration
    ; Author: Drezz
    ; Credits: RusJJ, GitHub

    [General]
    ; 20-119 = FPS cap
    ; 120 = Unlimited (native frame-limit value 0)
    Framerate=120

The previous `VSyinc` toggle is replaced by the Framerate slider. EGL VSync is disabled automatically while Framerate control is active.

## Technical notes

- The native frame-limit patch uses the same GTA SA 2.00 ARM32 and 2.10 ARM64 locations used by GTA:SA More Settings.
- **120 is a special Unlimited sentinel**, not a 120 FPS target.
- Actual performance still depends on the device, graphics driver, scene complexity, and game workload.
- Disabling VSync can cause screen tearing. Higher frame rates can also increase device load, heat, and battery use.
- If another mod changes the same native frame-limit locations, the last applied patch may take effect.

## Plugin files

| ABI | Filename |
|---|---|
| `armeabi-v7a` | `libVSyinc32.so` |
| `arm64-v8a` | `libVSyinc64.so` |

## Credits

- **Author:** Drezz
- **Credits:** RusJJ, GitHub

## Build

GitHub Actions builds both supported ABIs. Check the [Actions page](https://github.com/DrezzGG/fps-unlockSA/actions) for build status and artifacts.
