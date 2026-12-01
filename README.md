# Black Ops III Zombies on PS5 — 120 FPS target

This patch targets **120 FPS in offline Zombies** on PS5. To see up to 120 frames per second, use a monitor or TV that supports **120 Hz from the PS5 over HDMI**. Frame rate varies by map and graphics settings.

The patch XML and optional settings menu support the US PS4 release of Black Ops III (`CUSA02290`, update `01.33`) running on PS5.

## Install the settings

1. Copy [CUSA02290.xml](patches/CUSA02290.xml) to `/data/user/patches/xml_orbis/CUSA02290.xml` on the console.
2. Run [ps-patch-system](https://github.com/illusionyy/ps-patch-system) and open Black Ops III in Patch Manager.
3. For the 120 FPS target, enable **120 Hz VideoOut** in Patch Manager and **Disable engine frame limiter (experimental)** in the BO3 settings. Fully close and relaunch BO3 to apply your selections.

| Group | Controls |
| --- | --- |
| General | Disable the engine frame limiter, skip startup logos |
| Zombies FOV | Stock, 90°, 100°, 110° |
| Anti-aliasing | Stock, FXAA, SMAA 1x, Filmic SMAA 1x, SMAA T2x |
| Image clarity | 16x anisotropic filtering, disable motion blur, chromatic aberration or weapon aim depth of field |
| Lighting and shadows | Reduce bloom, volumetric lighting samples or the number of shadow-casting actors |

During testing, OnionHEN reported about 120 FPS in a Zombies map with the frame limiter disabled. Console testing also confirmed the startup logo skip and the FOV fix for main-menu framing.

## Open the menu while playing

1. Start Patch Manager and load `bo3-zombies-menu.elf` with your existing payload manager.
2. In BO3, pause local Zombies, hold **L1 + R1**, then **click the touchpad**. The menu opens in the PS5 system browser. If BO3 is already running when you start the ELF, it requests the menu immediately. Running the ELF again also requests the existing menu.
3. Pick one FOV and one AA preset, or choose **Stock**. The menu rereads the values from Patch Manager after saving. Close the browser to return to BO3, then relaunch the game when you want the new settings to take effect.

The menu listens on console loopback port 23901 and uses the local Patch Manager web service on port 23900. Browser launch and background controller input still need testing on the target console.

## Build

Use the PS5 Payload SDK with libevent and the host utility `xxd`. The default SDK directory is `/opt/ps5-payload-sdk`.

```sh
make -C payload
```

The menu is built at `payload/build/bo3-zombies-menu.elf`. The older setup ELF creates a standalone profile and is optional.

[Executable inspection tool](tools/inspect_eboot.py) · [Earlier feature research](docs/feature-audit.md) · [Original technical plan](docs/technical-plan.md)
