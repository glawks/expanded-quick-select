# Changelog

## Unreleased

- RAC1: with "Use in-game font for page label" on, the gameplay page label now uses the game's small HUD font instead of the large one, so HD GUI texture packs that replace the small font texture apply to it. Paused or menu views keep the previous full-size fallback.

## 2.0.2

- Added a RAC1 setting, "Use in-game font for page label", to draw the page label under the weapon wheel in the game's native font instead of Oxanium. Changes apply while the game runs.
- RAC1: changing Weapon wheels in the launcher now applies while the game runs (OpenRAC API 1.15+), including when Weapon Wheel Pause owns the wheel. The bridge already reports the page count on every event, so WWP picks it up from the next wheel opening.
- New optional `expanded-quick-select/label-style` service and `EQS_COMPAT_NATIVE_FONT` compatibility flag, so a wheel owner such as Weapon Wheel Pause can follow the in-game font setting for the label it draws.

## 2.0.1

- Added RAC2 PAL and NTSC-U v2.00 support, including regional gameplay and editor address profiles and per-level editor callback detection.
- Isolated additional-wheel layouts by RAC2 disc version while retaining existing NTSC-U v1.01 data.
- Fixed the RAC2 gameplay page indicator appearing before the native wheel opens, including when interacting with vendors.
- Page indicator visibility follows the native HUD wheel fade independently of the Quick Select pause setting.
- Preserved RAC1 support and existing save/weapon-selection behaviour.

RAC2 PAL and NTSC-U v2.00 have been tested in-game on Windows. Other platforms require further gameplay testing.

## 2.0.0

- Reworked native Quick Select integration for RAC1.
- Optional platform-independent Weapon Wheel Pause service bridge (OpenRAC API 1.42+), retaining standalone operation.
- Wheel-relative Oxanium RAC1 gameplay page indicator with native fallback.
- RAC2 NTSC-U v1.01 support: native gameplay and pause editor, automatic extra-wheel population, per-save persistent custom layouts and clear-slot support.
- RAC2 device-aware prompts and configurable keyboard editor actions.
- Preserved existing RAC1 layouts and read-only compatibility API.
- SDK 1.42.0, six-platform CI, archive checks, signed GitHub artifact provenance, font licensing, and opt-in verbose diagnostics.

RAC2 PAL/NTSC-U v2 are unsupported; further non-Windows gameplay testing is needed.

## 1.0.4

- Release provenance and tag-based attestation fixes.

## 1.0.3

- Read-only compatibility API and known Walloper/Revolverator native carrier-icon allowance.

## 1.0.2

- Contextual Android editor page controls and combined six-platform installer.
