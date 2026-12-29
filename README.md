# Drezz Booster

A GTA San Andreas Android (AML) plugin that adds a dedicated **Drezz Booster** settings tab through SAUtils.

## Drezz Booster settings

The plugin creates a separate SAUtils tab named **Drezz Booster**. It does not place these controls under the game's **Settings → Game** category.

| Setting | Options | Current implementation |
|---|---|---|
| Framerate | 20–119 FPS; 120 = Unlimited | Native frame-limit patch + EGL VSync disabled |
| LOD Scale | 0–250% | UI/config implemented; game patch pending |
| Fix Physics High FPS | Off / On | UI/config implemented; game patch pending |
| PostFx | Off / Low / Medium / High | UI/config implemented; game patch pending |
| Draw Distance | 0–250% | UI/config implemented; game patch pending |
| Shadow Quality | Off / Low / High | UI/config implemented; game patch pending |
| Frame Pacing | Off / On | UI/config implemented; game patch pending |
| FPS Counter | Off / On | UI/config implemented; counter rendering pending |
| Config Preset | Default / Performance / Balanced / Quality | UI/config implemented; preset application pending |

### Framerate

- **20–119** applies the selected FPS cap.
- **120** is displayed as **Unlimited**. It maps to native value 0; it is not a 120 FPS cap.
- EGL VSync is disabled automatically so display synchronization does not impose an additional cap.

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

Configuration filename: net.drezz.VSyincLimiter.ini

~~~ini
; Drezz Booster configuration
; Author: Drezz

[General]
; 20-119 = FPS cap; 120 = Unlimited
Framerate=120

; Placeholder settings are saved even before their engine patches are ready.
LODScale=100
FixPhysicsHighFPS=0
PostFx=2
DrawDistance=100
ShadowQuality=2
FramePacing=0
FPSCounter=0
ConfigPreset=0
~~~

## Technical notes

- The Framerate patch uses the known GTA SA 2.00 ARM32 and 2.10 ARM64 frame-limit locations.
- 120 is a special Unlimited sentinel, not a 120 FPS target.
- The SAUtils tab currently uses the built-in menu_mainsettings texture as its icon fallback. A dedicated GTA SA logo texture can replace it when an appropriate texture asset is added.
- If another mod writes to the same native frame-limit locations, the last applied patch may take effect.
- Disabling VSync can cause screen tearing. Higher frame rates can increase device load, heat, and battery use.

## Build

GitHub Actions builds both supported ABIs. Check the [Actions page](https://github.com/DrezzGG/fps-unlockSA/actions) for build status and artifacts.

## Credits

- Author: Drezz
- SAUtils / AML community
