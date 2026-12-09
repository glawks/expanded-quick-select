# Expanded Quick Select

Adds up to **eight independently configurable eight-slot Quick Select wheels** (64 slots) to [OpenRAC](https://github.com/OpenRAC/OpenRAC). Two wheels are enabled by default. Each extra wheel retains its own assignments for each save slot.

## Supported games

| Game | Disc versions | Status |
| --- | --- | --- |
| Ratchet & Clank | PAL, NTSC-U | Supported; Windows NTSC-U tested in-game |
| Going Commando | NTSC-U v1.01 | Supported; Windows tested |
| Going Commando | PAL, NTSC-U v2.00 | Supported; Windows tested |

OpenRAC mod API **1.31+** is required. API 1.41+ enables the RAC1 Oxanium gameplay label; earlier supported runtimes use native text. API 1.42+ is required for optional cross-platform Weapon Wheel Pause integration.

## Installation and configuration

1. Install the combined ZIP from [GitHub Releases](https://github.com/glawks/expanded-quick-select/releases) in the OpenRAC launcher, or install by repository URL: `https://github.com/glawks/expanded-quick-select`.
2. Enable Expanded Quick Select in Mods.
3. Set Weapon wheels to 1–8 (default 2). EQS activates automatically for the supported game in which it is installed and enabled. RAC1 and RAC2 are installed separately in OpenRAC.
4. RAC1 only: turn on **Use in-game font for page label** to keep the game's own font for the label under the weapon wheel instead of Oxanium. This one applies while the game runs.
5. Restart the game after changing other settings. In RAC1 on OpenRAC API 1.15+, Weapon wheels also applies while the game runs (from the next time the wheel or editor opens), with or without Weapon Wheel Pause.

The combined package includes Windows x86-64, Linux x86-64/ARM64, macOS ARM64/Intel and Android ARM64. OpenRAC selects the appropriate library.

## Controls

| Action | Controller | Keyboard/mouse |
| --- | --- | --- |
| Open gameplay wheel | Hold Triangle | Configured Quick Select binding |
| Gameplay previous/next page | L1/R1 | Mapped shoulder bindings |
| Editor previous/next page | L2/R2 | RAC2: Z/X by default |
| RAC2 clear highlighted slot | Square | Delete by default |
| Select/assign slots | Native controls | Native mouse/keyboard controls where supported |

The gameplay wheel starts on page 1 and cycles in both directions. RAC2 gameplay and editor prompts follow the active device. The gameplay page indicator follows the native wheel's visibility with Quick Select pause enabled or disabled. RAC2 editor keyboard binds can be configured in the mod settings; native L1/R1 slot-rotation labels belong to OpenRAC/the game. RAC1 uses its existing native editor controls.

For RAC1 Android Action-button touch mode, contextual L2/R2 page buttons are available in the editor when two or more wheels are configured. Classic touch mode uses standard virtual L2/R2 buttons.

## Saving and existing saves

Page 1 remains in the game's native save. Pages 2–8 are stored in persistent mod data separately per game and save slot. RAC2 extra-wheel data is isolated by disc version. RAC2 extra wheels initially fill from eligible owned weapons, and custom layouts (including intentionally empty slots) are preserved. RAC2 can fall back to native memory-card slot detection or use manual profiles. See [RAC2 support notes](docs/RAC2-DEV.md).

Reducing the number of wheels does not erase hidden pages. Disabling the mod does not delete extra-wheel data. Keep the mod-data folder when reinstalling or upgrading. Existing RAC1 sidecar layouts are retained.

## Compatibility

- Standalone: neither game requires Weapon Wheel Pause.
- RAC1: optional Weapon Wheel Pause 2.0.1 service integration on API 1.42+. The wheel owner draws the matching Oxanium label; EQS owns assignments. For the in-game font setting to apply to that label, Weapon Wheel Pause needs support for EQS's label-style service; older builds keep Oxanium. Both load orders have been tested on Windows NTSC-U.
- The [read-only compatibility API](docs/COMPATIBILITY-API.md) remains available, including the native Walloper/Revolverator carrier-icon allowance. Separate logical custom-weapon assignments are not supported.
- Earlier RAC1 Android builds have been reported working in-game. Linux/macOS, RAC1 PAL and other device configurations need further 2.0 gameplay testing; native compilation does not establish gameplay compatibility.

## Troubleshooting

Check the configured wheel count, game disc version, and restart the game. For missing assignments, verify the correct save slot/profile and that the mod-data folder is writable. For issue reports, enable **Diagnostic logging** and restart, reproduce the issue and attach the OpenRAC log; normal operation retains important service, restore and warning messages without verbose per-page traces.

## Building and releases

C++17; official OpenRAC Mod SDK 1.42.0 pinned in `sdk.lock`. Native builds generate the Oxanium atlas with Python and Pillow. On Windows, `build.cmd` supports a Visual Studio 2022 x64 local build.

```sh
python tools/fetch_sdk.py
python -m pip install ninja 'Pillow==12.3.0'
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

For dependency-free core tests, configure with `-DBUILD_OPENRAC_MOD=OFF`. CI builds and verifies six platform packages, the combined installer, and SHA256SUMS. Only matching tag workflows attest and publish official releases. See [release instructions](docs/RELEASING.md) and [changelog](CHANGELOG.md).

## Licence

Original native code: [MIT](LICENSE), Copyright (c) 2026 glawks. The build-only atlas generator is GPL-3.0-only; Oxanium is SIL OFL 1.1. SDK-derived files retain their notices. See [third-party notices](THIRD_PARTY_NOTICES.md).
