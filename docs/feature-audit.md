# Feature audit

Audit date: 2026-11-30

Scope: Black Ops III PS4 title `CUSA02290`, update `01.33`, played as a PS4 title on a jailbroken PS5, local/private Zombies.

## 120 FPS unlock

No verified FPS-unlock patch for this title/update/mode was found in the reviewed sources. The PS5 compatibility listing reports BO3 at 60 FPS, with checkerboard/dynamic 2160-class rendering. This establishes a 60 FPS baseline report, not a proven upper limit of the engine or backward-compatibility runtime.

The implementation will need to identify the game's frame limiter, synchronization/present behavior, and any timing assumptions before changing them. A 120 Hz HDMI output is not itself evidence that the game is rendering 120 unique frames per second. Resolution selection and render resolution also need separate measurements.

## Skip startup intro

The title XML includes an independent **Skip startup logos** toggle for CUSA02290 v01.33. It selects the existing skip branches at executable VAs `0xef1a46` and `0xf03f32`. Each bypasses a request to play `BO3_Global_Logo_LogoSequence`. Each 22-byte signature matched once in the recorded executable. All twelve supported combinations of logo, frame limiter and FOV settings passed an offline patch application check.

The user confirmed on PS5 that enabling the toggle skipped the startup logo movie. Playback of a Zombies map loading movie still awaits separate confirmation.

## FOV slider

No verified PS4/PS5 CUSA02290 v1.33 FOV slider or validated FOV patch was found. Console reports describe the stock PS4/PS5 version as lacking the PC slider; those reports do not prove the FOV cannot be changed by a native patch. The PC feature is a behavioral reference only until the PS4 executable and data paths are inspected.

## Fast restart

The `fast_restart` command is used in PC BO3 modding references, and existing PS4 BO3 GSC injection tooling supports BO3 v1.33. A separate Zombies mod-menu source queues `fast_restart` and checks that a local match returns to round 1, but that source is Windows/PC and does not establish behavior on CUSA02290. Treat the command as a test candidate, not a confirmed PS4 feature.

## Existing PlayStation modding foundation

### BO3 Source Code Explorer

- [Zombies player setup](https://bo3explorer.zeroy.com/__zm_8gsc_source.html) calls `resetFov()` on connect and during spawn setup. If the PS4 build exposes a working FOV setter, check that the setting persists across both events.
- [Zombies faller AI](https://bo3explorer.zeroy.com/__zm__ai__faller_8gsc_source.html) reads `cg_fov` for a visibility check. [The Giant's teleporter client script](https://bo3explorer.zeroy.com/zm__giant__teleporter_8csc_source.html) reads `cg_fov_default`, but its example client write is commented out. These are script references. Neither setting name surfaced as a literal in the local patch EBOOT, and runtime support remains unverified.
- [Zombies round logic](https://bo3explorer.zeroy.com/zm_2gametypes_2__globallogic_8gsc_source.html) calls `map_restart(true)` in a round transition. Use it as a candidate for a local restart prototype and measure whether it returns to round one and how long it takes. The patch EBOOT contains both `map_restart` and `fast_restart` strings. Their relationship on this build remains unverified.
- The reviewed scripts provide gameplay references. They do not establish the PS4 renderer's active anti-aliasing path or how the PS5 selects a 120 Hz HDMI signal for the title.

- A public GSC compiler/injector documents BO3 v1.33 `.gscc` compilation and injection.
- A public Zombies SPRX release identifies CUSA02290 v1.33 and documents PS4 GoldHEN and PS5 NexHEN plugin loading.
- The reviewed GoldHEN cheat catalog entry for CUSA02290 v1.33 contains a Zombies god-mode patch, but no frame-rate or FOV patch.

These establish a viable mod-loading ecosystem. They do not provide the desired performance or FOV features.

## Findings table

| Feature | Verified on target build? | What the evidence supports |
| --- | --- | --- |
| PS4/PS5 Zombies mod loading | Partly | GSC and SPRX tools support BO3 1.33; a Zombies SPRX release lists CUSA02290 and NexHEN |
| Fast restart command | No | Known in PC modding; must be called and validated in target PS4 build |
| FOV slider | No | No target-specific implementation located |
| 120 FPS unlock | No | No target-specific patch located; compatibility listing reports 60 FPS |

## Sources

- PS4 GSC compiler/injector: <https://github.com/someguythatmods/ps4-bo3-gsc-injector>
- BO3 Zombies SPRX release (CUSA02290 v1.33, PS4/PS5): <https://github.com/xexpoiiison/DayBreak-SPRX-Release>
- GoldHEN CUSA02290 v1.33 cheat catalog: <https://github.com/GoldHEN/GoldHEN_Cheat_Repository/blob/main/json/CUSA02290_01.33.json>
- BO3 PS5 compatibility data: <https://www.backwards-compatible.com/games/call-of-duty-black-ops-iii/>
- PC-side Zombies mod-menu reference for `fast_restart`: <https://github.com/Salc-wm/Source-code-BO3-Zombies-Mod-Menu>
