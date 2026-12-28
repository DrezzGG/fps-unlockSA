# VSyinc Limiter

A lightweight Android Mod Loader (AML) plugin for **Grand Theft Auto: San Andreas (Android)**. It controls the game's EGL VSync interval to remove or restore the VSync-based frame-rate ceiling.

> **Important:** This plugin only controls EGL VSync. It does **not** remove or modify GTA SA's internal 30 FPS Frame Limiter. Install **GTA:SA More Settings** as well if you need to change the game's own FPS limit.

## Requirements

### Required

- **GTA San Andreas for Android** with a compatible AML setup.
- **Android Mod Loader (AML) 1.2 or newer.**
- **GTA:SA More Settings** — required to change the game's internal FPS limit. Without it, GTA SA's built-in Frame Limiter can keep the game capped at 30 FPS even when VSync is disabled.

Links:
- [GTA:SA More Settings — GitHub](https://github.com/AndroidModLoader/GTASA_MoreSettings)
- [More Settings releases](https://github.com/AndroidModLoader/GTASA_MoreSettings/releases)

### Optional

- **SAUtils 1.4 or newer** — adds the **VSyinc** toggle to the game's **Settings → Game** page, allowing you to switch VSync on or off without editing the INI file.

Links:
- [SAUtils — GitHub](https://github.com/AndroidModLoader/SAUtils)
- [SAUtils releases](https://github.com/AndroidModLoader/SAUtils/releases)

**Dependency note:** SAUtils is optional for VSyinc Limiter itself. However, GTA:SA More Settings also integrates with SAUtils for its in-game settings, so install the SAUtils version required by More Settings when using that mod.

## Installation

1. Install AML 1.2 or newer for your GTA SA Android installation.
2. Install GTA:SA More Settings. This is needed to change the game's internal FPS limit.
3. (Optional) Install SAUtils 1.4 or newer if you want the VSyinc toggle inside **Settings → Game**. If More Settings requires SAUtils, install it even if you do not need the VSyinc menu entry.
4. Download the correct VSyinc Limiter build for your device architecture:
   - **32-bit ARM:** `libVSyinc32.so`
   - **64-bit ARM:** `libVSyinc64.so`
5. Place the plugin file in your GTA SA AML `mods` folder.
6. Launch the game. If SAUtils is installed, open **Settings → Game** and find **VSyinc**.

Use the 32-bit plugin only with a 32-bit game environment, and the 64-bit plugin only with a 64-bit game environment. Do not install both variants together.

## How it works

The plugin hooks EGL buffer swapping and applies the configured EGL swap interval:

| Setting | EGL VSync | Result |
|---|---:|---|
| `VSyinc=0` / **Off** | 0 | Disables VSync synchronization; removes the VSync-based refresh-rate ceiling. |
| `VSyinc=1` / **On** | 1 | Enables normal VSync synchronization; frame presentation follows the display refresh cycle. |

### ⚠️ Important FPS warning — read before configuring

- **VSyinc Off = VSync disabled = FPS unlock from the VSync/Hz ceiling.**
- **VSyinc On = VSync enabled = FPS synchronized to the display refresh cycle.**
- **VSyinc Off does not automatically remove GTA SA's built-in 30 FPS Frame Limiter.** Without More Settings, the game may remain locked at 30 FPS.
- More Settings exposes GTA SA's own **FPS Limit** control. Configure that limit as desired; this plugin does not alter that internal limiter.
- "FPS unlock" here means removing the VSync-based cap, **not guaranteeing unlimited FPS**. Actual FPS depends on the device, GPU, game load, driver, and the game's separate FPS limit.
- Disabling VSync can cause screen tearing. Higher frame rates can also increase device load, heat, and battery use.

## Configuration

Configuration filename: `net.drezz.VSyincLimiter.ini`

    ; VSyinc Limiter configuration
    ; Author: Drezz
    ; Credits: RusJJ, GitHub

    [General]
    ; 0 = Off (VSync disabled / removes VSync Hz ceiling)
    ; 1 = On  (VSync enabled)
    VSyinc=0

If SAUtils is installed, the **VSyinc** setting appears in **Settings → Game** with exactly two choices: **Off** and **On**. The selected value is saved to the INI file.

Without SAUtils, the plugin still works; edit `VSyinc` in the INI file to change the behavior.

## Plugin files

| ABI | Filename |
|---|---|
| `armeabi-v7a` | `libVSyinc32.so` |
| `arm64-v8a` | `libVSyinc64.so` |

## Features

- Enable or disable EGL VSync.
- Live configuration read during buffer swapping.
- Optional SAUtils integration in the built-in **Settings → Game** page.
- Separate builds for ARMv7 and ARM64.
- Does not patch GTA SA's `CTimer`, `RsGlobal`, or internal FPS limiter.

## Credits

- **Author:** Drezz
- **Credits:** RusJJ, GitHub

## Build

GitHub Actions builds both supported ABIs. Check the [Actions page](https://github.com/DrezzGG/fps-unlockSA/actions) for build status and artifacts.
