# Drezz Booster

A GTA San Andreas Android (AML) plugin that adds a dedicated **Drezz Booster** settings tab through SAUtils.

## Settings

The plugin creates a separate SAUtils tab named **Drezz Booster**. These controls are not placed under the game's **Settings → Game** category.

| Setting | Options / range | Current status |
|---|---|---|
| Framerate | 20–240 FPS | Implemented: applies the native frame-limit patch |
| VSync | Off / On | Implemented: applies the selected mode through `eglSwapInterval` |
| LOD Distance | 0–100% | Implemented: applies a per-world-scan multiplier to the native big-building low-LOD distance scale; device validation pending |
| Fix Physics High FPS | Off / On | Setting UI and config storage only; game-side fix pending |
| PostFx | Off / Low / Medium / High | Setting UI and config storage only; engine-side patch pending |
| Draw Distance | 0–350% | Implemented: updates native renderer LOD/far-clip distance globals; device validation pending |
| Shadow Quality | Off / Low / High | Setting UI and config storage only; engine-side patch pending |
| Frame Pacing | Off / On | Setting UI and config storage only; frame-pacing implementation pending |
| Fast Render Thread | Off / On | Setting UI and config storage only; thread behavior pending |
| Reflection Vehicle | Default / Off (All Vehicle) / Player Only | Setting UI and config storage only; reflection patch pending |
| Reflection Distance | 0–100% | Setting UI and config storage only; reflection patch pending |
| Shadow | Default / Player Only | Setting UI and config storage only; shadow patch pending |

**Framerate**, **VSync**, **Draw Distance**, and **LOD Distance** now have runtime code. Draw Distance and LOD Distance resolve native renderer globals by symbol name; their behavior still needs in-game validation. The other settings are saved and restored, but do not yet change the game's rendering or physics behavior.

### Framerate and VSync

- Framerate is a numeric cap from **20 to 240 FPS**. There is no Unlimited mode.
- VSync is independently configurable as **Off** or **On** and is applied through `eglSwapInterval` when the EGL surface or selected mode changes.
- Legacy values such as `Framerate=unlimited`, malformed values, and out-of-range values are normalized on load. The legacy or invalid framerate value falls back to **120 FPS**.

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
   - ARM32: `libDrezzBooster32.so`
   - ARM64: `libDrezzBooster64.so`
4. Put the matching binary in the GTA SA AML mods folder.
5. Launch the game and open the **Drezz Booster** tab in Settings.

Install only the binary matching the game's ABI.

## Configuration

Configuration filename: `net.drezz.Booster.ini`

All settings are stored in the `[General]` section. These are the default values created by the plugin:

~~~ini
; Drezz Booster configuration
; Author: Drezz

[General]
; Framerate cap: 20-240 FPS
Framerate=120

; VSync: 0 = Off, 1 = On
VSync=0

; LOD Distance: 0-100 (%)
LODDistance=100

; Fix Physics High FPS: 0 = Off, 1 = On
FixPhysicsHighFPS=0

; PostFx: 0 = Off, 1 = Low, 2 = Medium, 3 = High
PostFx=2

; Draw Distance: 0-350 (%)
DrawDistance=100

; Shadow Quality: 0 = Off, 1 = Low, 2 = High
ShadowQuality=2

; Frame Pacing: 0 = Off, 1 = On
FramePacing=0

; Fast Render Thread: 0 = Off, 1 = On
FastRenderThread=0

; Reflection Vehicle: 0 = Default, 1 = Off (All Vehicle), 2 = Player Only
ReflectionVehicle=0

; Reflection Distance: 0-100 (%)
ReflectionDistance=0

; Shadow: 0 = Default, 1 = Player Only
ShadowMode=0
~~~

On startup, numeric settings are strictly parsed and normalized to their supported ranges. Invalid or malformed values are replaced with their documented defaults, and out-of-range values are clamped and written back to the config file.

## Technical notes

- The Framerate patch targets GTA SA 2.00 ARM32 and 2.10 ARM64.
- Draw Distance (0–350%) updates `CRenderer::ms_lodDistScale`, `CRenderer::ms_fFarClipPlane`, and `CDraw::ms_fLODDistance` when those symbols are available. Its minimum value keeps a small non-zero far clip to avoid an invalid camera range.
- LOD Distance (0–100%) hooks `CRenderer::ScanWorld()` and applies its multiplier after `ConstructRenderList()` calculates the engine's per-frame `CRenderer::ms_lowLodDistScale` value. This affects the big-building distance threshold used during world visibility scanning, independently from overall Draw Distance. Lower values make big buildings switch away from their higher-detail representation sooner; this is an LOD transition, not a post-process blur filter.
- Diagnostic output is written to `/sdcard/Android/data/com.rockstargames.gtasa/files/drezz-booster.log` (with an internal app-files fallback if the external app directory is unavailable).
- SAUtils 1.4 does not expose a public API to remove the game's built-in Display → Draw Distance row. Hiding that native row requires a separate GTA menu hook and is not included yet.
- The SAUtils tab uses the built-in GTA SA `menu_display` texture for its icon, rather than the generic `menu_mainsettings` gear icon.
- If another mod writes to the same native frame-limit locations, the last applied patch may take effect.
- Disabling VSync can cause screen tearing. Enabling VSync may synchronize output to the display refresh rate, so the selected FPS cap may not be reached.
- Higher frame rates can increase device load, heat, and battery use.

## Build

GitHub Actions builds both supported ABIs and runs the config validation unit tests. Check the [Actions page](https://github.com/DrezzGG/fps-unlockSA/actions) for build status and artifacts.

## Credits

- Author: Drezz
- SAUtils / AML community
