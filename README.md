# Drezz Booster

A GTA San Andreas Android (AML) plugin that adds a dedicated **Drezz Booster** settings tab through SAUtils.

## Drezz Booster settings

The plugin creates a separate SAUtils tab named **Drezz Booster**. It does not place these controls under the game's **Settings → Game** category.

| Setting | Options | Current implementation |
|---|---|---|
| Framerate | 20–240 FPS | Native frame-limit patch |
| VSync | Off / On | EGL swap interval follows the selected setting |
| LOD Scale | 0–250% | UI/config implemented; game patch pending |
| Fix Physics High FPS | Off / On | UI/config implemented; game patch pending |
| PostFx | Off / Low / Medium / High | UI/config implemented; game patch pending |
| Draw Distance | 0–250% | UI/config implemented; game patch pending |
| Shadow Quality | Off / Low / High | UI/config implemented; game patch pending |
| Frame Pacing | Off / On | UI/config implemented; game patch pending |
| FPS Counter | Off / On | UI/config implemented; counter rendering pending |

### Framerate and VSync

- Framerate is a numeric cap from **20 to 240 FPS**; there is no Unlimited mode.
- VSync is independently configurable as **Off** or **On** and is applied through `eglSwapInterval` when the EGL surface or setting changes.
- Older config values such as `Framerate=unlimited` are migrated to the numeric default of `120` on load.

The other controls are intentionally exposed now as requested, even though their engine-side implementations are not complete yet. Their selections are stored in the configuration file and restored on the next launch.

## Requirements

- Grand Theft Auto: San Andreas for Android with a compatible AML installation.
- Android Mod Loader (AML) 1.2 or newer.
- SAUtils 1.4 or newer.

Links:
- [SAUtils GitHub](https://github.com/AndroidModLoader/SAUtils)
- [SAUtils releases](https://github.com/AndroidModLoader/SAUtils/releases)

## Installation

1. Install AML 1.2 or newer.
2. Install SAUtils 1.4 or newer.
3. Download the correct plugin binary for the game's ABI:
   - ARM32: libDrezzBooster32.so
   - ARM64: libDrezzBooster64.so
4. Put the matching binary in the GTA SA AML mods folder.
5. Launch the game and open the **Drezz Booster** tab in Settings.

Install only the binary matching the game's ABI.

## Configuration

Configuration filename: `net.drezz.Booster.ini`

~~~ini
; Drezz Booster configuration
; Author: Drezz

[General]
; Framerate cap: 20-240 FPS
Framerate=120

; VSync: 0 = Off, 1 = On
VSync=0

; Placeholder settings are saved even before their engine patches are ready.
LODScale=100
FixPhysicsHighFPS=0
PostFx=2
DrawDistance=100
ShadowQuality=2
FramePacing=0
FPSCounter=0
~~~

## Technical notes

- The Framerate patch uses the known GTA SA 2.00 ARM32 and 2.10 ARM64 frame-limit locations.
- The SAUtils tab uses the built-in GTA SA `menu_display` texture for its icon, rather than the generic `menu_mainsettings` gear icon.
- If another mod writes to the same native frame-limit locations, the last applied patch may take effect.
- Disabling VSync can cause screen tearing. Enabling VSync may synchronize output to the display refresh rate, so the selected FPS cap may not be reached. Higher frame rates can increase device load, heat, and battery use.

## Build

GitHub Actions builds both supported ABIs. Check the [Actions page](https://github.com/DrezzGG/fps-unlockSA/actions) for build status and artifacts.

## Credits

- Author: Drezz
- SAUtils / AML community
