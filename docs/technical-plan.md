# Technical plan

## Approach

Treat this as a hybrid project. A GSC script can provide Zombies-side commands and menu behavior; a native runtime module or exact-build runtime patch will likely be needed for frame pacing and any FOV control that is not exposed to GSC. Keep one user-facing package and separate the internals by feature.

The plugin route has a public compatibility precedent for CUSA02290 v1.33 under NexHEN. The GSC route has a public injector precedent for BO3 v1.33. Neither source supplies the requested frame unlock or FOV implementation.

## Patch format

The current deliverable is a [PS Game Patch XML](https://github.com/illusionyy/PS-Game-Patch#developing-patches) for fixed settings verified on the PS4 executable for CUSA02290 v1.33. This is the format used by the [PS4 GTA V patch](https://github.com/illusionyy/PS-Game-Patch/blob/main/patches/xml/GrandTheftAutoV-Orbis.xml). Prioritize frame pacing, an anti-aliasing preset, and a fixed FOV if the game exposes a suitable setting. Title-wide HDMI mode selection may require a separate mechanism, depending on where PS5 backward compatibility selects it. The setup ELF and interactive menu are outside the current scope.

## Milestones

1. **Capture target build evidence.** Record the installed title ID/version, executable hash, PS5 firmware and loader, display mode, game mode/map, and baseline frame timing. Keep game files local; do not commit them.
2. **Prove a harmless runtime attach.** Load a minimal diagnostic plugin in the PS4 game process, confirm the CUSA02290 v1.33 build, and log module mapping without writing game memory.
3. **Investigate the 120 FPS path.** Inspect the target executable and runtime behavior for frame caps, present interval/vsync, frame timing, and resolution selection. Test hypotheses independently and retain original bytes for rollback.
4. **Prototype FOV control.** Determine whether the target exposes a suitable Dvar or whether a native view calculation must be changed. Add a bounded slider only after single-player Zombies testing.
5. **Validate fast restart.** Invoke the candidate restart command in a local Zombies match, then confirm the same map restarts and match state returns to round 1. Add UI only after the behavior is reliable.
6. **Integrate and package.** Use one menu/config surface, with independent FOV and FPS controls, build identification, mismatch rejection, and reversible patches.

## Title-wide 120 Hz HDMI output

- Identify where the PS5 selects the HDMI mode for a PS4 title. The user measured 1080p at 120 Hz in an offline Rocket League match (`CUSA01163`, update `2.39`) and 60 Hz in BO3 Zombies on the same setup.
- Target 1080p at 120 Hz from the front end through Campaign, local Multiplayer, and local Zombies.
- Confirm the monitor reports 120 Hz in each available offline mode, after loading a match or mission, and after returning to the menu.

## Local Zombies 120 FPS acceptance criteria

- Measure whether Zombies produces 120 distinct gameplay frames per second.
- Test a repeatable Zombies scene and report average, 1% low, and frame-time variance.
- Verify gameplay timing, input response, animation, physics, and restart behavior at the new rate.
- If 120 FPS cannot be sustained, measure a frame-rate/resolution tradeoff rather than calling the target achieved.

## Image clarity during camera turns

Improve anti-aliasing for the PS4 build on PS5. The reported symptom is smearing while turning the camera in local Zombies. The cause is unverified. Compare a stationary view and a repeatable camera pan in the same scene to distinguish anti-aliasing or reconstruction artifacts from motion blur and display ghosting. Evaluate edge shimmer, detail in motion, and frame time against the 120 FPS target of about 8.33 ms per frame.

The patch executable contains labels for FXAA, SMAA 1x, SMAA T2x, and their Filmic SMAA variants, plus checkerboard upsampling passes that use motion vectors. The scan did not establish which paths the PS5 actually runs in Zombies or which options the PS4 build can select. Identify the active path before choosing a comparison mode. Built-in SMAA 1x is a candidate for comparison if selectable and the active mode uses temporal accumulation.

## Patch discipline

- Identify the executable by title ID, update number, and cryptographic hash.
- Require a unique expected-byte match before patching; reject unknown builds.
- Keep modifications runtime-only at first and restore original bytes on unload/exit.
- Do not use guessed offsets or write to memory until the relevant code path is understood.
- Verify HDMI output across offline modes and keep gameplay patch testing in local Zombies.
