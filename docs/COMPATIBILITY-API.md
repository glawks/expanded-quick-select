# Optional compatibility API v1

**Introduced in Expanded Quick Select v1.0.3.** EQS continues to work
independently and does not require any external mod.

- Header: `include/expanded_quick_select/compat_api.h`
- Export: `openrac_expanded_quick_select_query(1)`
- Discovery: resolve the symbol from the **already loaded** EQS plugin;
  never load a second copy just to obtain the API. On Windows, clients can
  use `GetModuleHandleW(L"expanded_quick_select.dll")` followed by
  `GetProcAddress`. Other platforms export the symbol too, but cross-mod
  discovery there is not yet tested.
- Thread: call from OpenRAC's game thread. Verify table size, version,
  pointers and each result before use.

The API table contains `get_state` and `get_slots`, both returning 1 on
success and 0 on failure. Before calling, set each output structure's
`size` to `sizeof(output)`.

`get_state` exposes `page_count` (1–8), zero-based `gameplay_page`
and `editor_page`, and flags for whether each screen is open. An inactive
page has value `EQS_COMPAT_NO_PAGE`. `get_slots(page)` returns a copy
of eight **native** item IDs for that configured page.

Since 2.0.2, `flags` also carries `EQS_COMPAT_NATIVE_FONT` while the player
has chosen the game's own font for the page label.

## Label style service (2.0.2+)

A mod that draws the page label itself (the Weapon Wheel Pause wheel owner)
can follow the same choice through OpenRAC's service API:
`mod.service<eqs_label_style_v1>(EQS_LABEL_SERVICE, EQS_LABEL_SERVICE_VERSION)`
(see `wheel_bridge.h`). Check `size >= sizeof(eqs_label_style_v1)` and a
non-null `native_font`, then call `native_font()` each time the label is drawn:
it follows launcher changes while the game runs. When it returns 1, draw with
the game's font instead of Oxanium. If the service is absent, keep Oxanium.

## Custom-weapon boundary

This read-only interface does **not** distinguish original Walloper
(native item 18) from Revolverator (logical key `0x10012`), which uses
the same native carrier. Never write a logical custom key into the game's
native favourites or item tables.

EQS keeps its original save scheme: page 1 in the game's save, pages 2–8
in EQS's existing sidecars. This API cannot assign or persist logical custom
weapons to secondary pages. A separate versioned binding protocol would be
needed to support that safely.

## HUD compatibility

v1.0.3 also allows cached icon 60018 and live icon 60037 (or the reverse)
**only** for native item 18. For every other item, the same strict HUD
validation still applies. This addresses a known Walloper/Revolverator
carrier-icon mismatch during page projection; it does not repair custom
HUD textures, post-respawn icons or another mod's ammunition handling.

## Integration and testing status

Revolverator has an experimental `eqs-compat-pr` integration that reads
this API. Windows NTSC-U tests have confirmed that independent EQS wheels
can retain their native assignments while Revolverator is equipped, but
Revolverator's icon may still be wrong after death and respawn. Its original
post-respawn ammo-capacity bug is independent and outside this release.

The EQS automated build covers Windows x86-64, Linux x86-64/aarch64,
macOS arm64/x86-64 and Android ARM64. Build success alone does not verify
EQS's new interop on every operating system or RAC1 PAL.

## EQS 2.0 wheel-owner service (RAC1)

The read-only API above remains available. Separately, EQS provides `expanded-quick-select/wheel-page` version 1 and discovers `weapon-wheel-pause/eqs-wheel-owner` version 1 using OpenRAC API 1.42. See `include/expanded_quick_select/wheel_bridge.h`. Both services are discovered after mod loading. This replaces the old Windows DLL-only wheel bridge, not the read-only API. Both compatible mods are required for this optional integration; either works alone. Tested in both load orders on Windows NTSC-U; other platforms need in-game testing.

## Custom Weapon Framework custom weapons (RAC2, 2.1.0+)

EQS optionally uses the Custom Weapon Framework's service, `custom-weapon-framework/registry` version 1
(framework 0.57.0+; 2.1.1+ also falls back to the old name `openrac-weapons/registry` of framework
0.53 to 0.56)
(header copied into `include/openrac-weapons/service.h`, MIT). It looks the service up in
`on_mods_loaded` and uses it only if the table is large enough for the quick select calls added in
openrac-weapons 0.53.0 (`slot_weapon`, `set_slot_weapon`, `claim_quick_select`). Neither mod
requires the other.

- Every custom weapon shows in the game as the same item, the catalog's `item` (33). EQS never
  adds that item as a stock weapon. It also accepts any icon on a slot holding it, because the
  framework gives each slot its own weapon's icon.
- With two or more wheels, EQS calls `claim_quick_select(1)`. The framework then stops putting
  newly bought weapons on wheel 1, and EQS places owned custom weapons on wheels 2-8 instead (in
  registration order, only on wheels the player hasn't customised, and never twice).
- Whenever EQS writes a page into the 8 native slots (the gameplay wheel, the editor's ring), it
  calls `set_slot_weapon(slot, weapon)` for each slot. It does the same when it puts wheel 1
  back, using `slot_weapon` values it read before swapping. The framework uses that map to bind,
  name, colour and equip each slot. It reads the slot the wheel closed on from the map as it was
  on the previous tick, because EQS puts wheel 1 back as the wheel closes.
- Wheel 1's custom weapons stay in the framework's own save data. Wheels 2-8 keep each custom
  weapon's id in `weapons/save-slot-N-page-M.txt` (`EQSW1`, then 8 lines). The wheel's item file
  keeps 0 in that slot.
