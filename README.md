# Black Ops III Zombies on PS5 — 120 FPS target

This patch targets **120 FPS in offline Zombies** on PS5. To see up to 120 frames per second, use a monitor or TV that supports **120 Hz from the PS5 over HDMI**. Frame rate varies by map and graphics settings.

The patch XML and optional settings menu support the US PS4 release of Black Ops III (`CUSA02290`, update `01.33`) running on PS5.

## Choose how to run the patches

Both routes use the same [CUSA02290.xml](patches/CUSA02290.xml). Choose one tool to apply the BO3 patches. The optional `bo3-zombies-menu.elf` adds a browser menu to the Patch Manager route. OnionHEN users can manage the XML directly in Toolbox.

### Patch Manager

1. Fully close BO3 and copy the XML to `/data/user/patches/xml_orbis/CUSA02290.xml` on the console.
2. Start [ps-patch-system](https://github.com/illusionyy/ps-patch-system). Open Black Ops III in Patch Manager and select the patches you want.
3. For the 120 FPS target, enable **120 Hz VideoOut** in Patch Manager and **Disable engine frame limiter (experimental)** under BO3. Launch the game.

### OnionHEN Toolbox

1. Fully close BO3 and copy the XML to `/data/OnionHEN/patches/xml/CUSA02290.xml`. Leave Patch Manager and the BO3 menu ELF unloaded for this route.
2. Open **Toolbox → Game → Game Patches (XML)**, choose Black Ops III and select your patches.
3. For the 120 FPS target, enable **Disable engine frame limiter (experimental)** for BO3 and turn on OnionHEN’s global **Forced 120Hz output** setting. Launch the game.

The OnionHEN route requires a build with XML patch support and, for 120 Hz, the forced-output option. The standalone route still needs a BO3 console test. [OnionHEN documentation](https://github.com/aydencharles/onionHEN/blob/main/README.md#game-patches-xml)

On either route, check the monitor’s signal information for **120 Hz** and an FPS overlay **inside a Zombies map** for the game’s frame rate.

## Available settings

| Group | Controls |
| --- | --- |
| General | Disable the engine frame limiter, skip startup logos |
| Zombies FOV | Stock, 90°, 100°, 110° |
| Anti-aliasing | Stock, FXAA, SMAA 1x, Filmic SMAA 1x, SMAA T2x |
| Image clarity | 16x anisotropic filtering, disable motion blur, chromatic aberration or weapon aim depth of field |
| Lighting and shadows | Reduce bloom, volumetric lighting samples or the number of shadow-casting actors |

During the Patch Manager test, the OnionHEN FPS overlay reported about 120 FPS in a Zombies map with the frame limiter disabled. Console testing also confirmed the startup logo skip and the FOV fix for main-menu framing.

## Optional browser menu for Patch Manager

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
