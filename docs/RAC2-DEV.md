# RAC2 support in Expanded Quick Select 2.0

RAC2 NTSC-U v1.01 is supported. PAL and NTSC-U v2.00 are experimental on this branch. Separate address profiles use OpenRAC release maps and region-specific editor callbacks; some addresses are derived from data-move runs. Use disposable saves until gameplay and persistence are verified. Extra-wheel sidecars for these discs are isolated from NTSC-U v1.01. Install and enable EQS in RAC2 in the OpenRAC launcher; no additional activation setting is required.

Gameplay: hold Triangle or the mapped Quick Select key; L1/R1 change pages. Extra wheels initially auto-populate from eligible owned weapons. In the native pause Quick Select editor, use L2/R2 or the configurable Z/X keys to switch pages, and Square or Delete to clear the highlighted slot. Native assignment and slot navigation remain unchanged.

Page 1 uses native save data. Additional pages and custom layouts are stored in the RAC2-specific mod-data sidecars, keyed by save slot/card or a manual profile. Custom layouts and deliberately empty slots survive reloading and restarting; the primary wheel is restored before native editor exit. Automatic slot detection falls back to native memory-card state when the host does not provide the active slot. Manual profiles are available if needed.

Windows NTSC-U gameplay, keyboard/mouse and controller editor controls, and save persistence have been tested. Other platforms have not been confirmed in game. The native L1/R1 editor rotation labels are owned by the game, not EQS; keyboard prompt replacement there is an upstream concern.
