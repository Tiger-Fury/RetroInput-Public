# Torrente 3: The Protector - RetroInput v1.1.1

[Downloads and checksums](https://github.com/Tiger-Fury/RetroInput-Public/releases/tag/torrente3-v1.1.1)

Controller support, console-style prompts and configurable pedestrian/world fixes
for the analyzed English PC executable. The optional Spanish language add-on keeps
that executable and works with the same adapter.

## What is new in v1.1.1

- Reversed both right-stick map pan axes for the expected controller direction.
- Disabled the controller-driven mouse pointer in the Profile and Tasks screens,
  preserving native menu selection and confirmation.
- Fixed Y/Triangle carrying through from menu cancellation into gameplay.
  Release the button before pressing it again to use a door or exit a vehicle.
- Enabled 8x MSAA through the bundled DXWrapper configuration for smoother edges,
  including shadows. This does not replace the game's shadow geometry.
- Save naming remains mouse-only by design, as the native input screen does not
  support keyboard or controller navigation.

I tested the controller fixes and graphics setting on the English game on
29 December 2026. Thanks to CatalonianPunIntended for the feedback in
[issue #1](https://github.com/Tiger-Fury/RetroInput-Public/issues/1).

## Downloads and installation

- **RetroInput-Torrente-3-v1.1.1-Fix-Pack-Win32.zip**: RetroInput plus the tested
  DXWrapper, Ultimate ASI Loader and AlphaYellow widescreen fix, their settings,
  credits and licence notices.
- **[Torrente-3-Spanish-Language-Pack-v0.1-Test1.zip](https://github.com/Tiger-Fury/RetroInput-Public/releases/tag/torrente3-v1.1.0)**: optional Spanish text,
  menu/font assets, voices and videos, with a separate installer and uninstaller.
  This remains the unchanged, separately available, partially tested language conversion; it does not contain an EXE.

Close the game before changing files. Back up any files with matching names first.
For a fresh English installation, copy the fix pack's eight DLL/ASI/INI files
beside `Torrente3.exe`. Keep the included documentation and `Licenses` folder.
Do not copy the contents of the Spanish add-on directly over the game: follow its
README and run `Install-Spanish.ps1 -GamePath 'C:\Games\Torrente 3'` from the
extracted add-on folder, outside the game directory.

**Already using display fixes?** Update only `Torrente3Input.asi` and add
`Torrente3Input.ini` if absent. Preserve your existing INI customizations, loader,
DXWrapper and widescreen fix. The bundled display components are the exact
versions used in testing, not a requirement to overwrite another working setup.

The tested stack uses `dinput8.dll` for ASI loading and `d3d8.dll` as the DXWrapper
stub. DXWrapper's own plugin loading is disabled to avoid loading the same ASI
twice. The supplied DXWrapper configuration enables D3D8-to-D3D9, a 60 FPS cap
and 8x MSAA. For existing setups, edit `AntiAliasing` under `[d3d9]` in `dxwrapper.ini`
without replacing your other settings. Use 4 or 0 if 8 causes compatibility or
performance problems.
The widescreen fix uses desktop resolution, FOV factor 1.0 and leaves intro-video
skipping disabled; RetroInput adds manual Start-button skipping where allowed.

Install Microsoft's Visual C++ 2015-2022 **x86** runtime if required. Keep native
keyboard/mouse bindings at defaults. `INPUT.CFG`, saves and game data are not
included in the fix pack. Launch the existing English executable with its own
game folder as the working directory, including after installing Spanish.

To remove RetroInput, close the game and remove `Torrente3Input.asi` and its INI.
Restore backed-up display files if you replaced them. To undo Spanish, use its
`Uninstall-Spanish.ps1` and retain `Torrente3-Spanish-Backup` until restoration.

## Controls

| Control (Xbox / PlayStation) | On foot | Driving |
|---|---|---|
| Left stick | Move | Steer |
| Right stick | Camera | Horizontal camera; up accelerates, down brakes |
| A / Cross | Kick; shoot/throw held fork | Accelerate |
| B / Circle | Punch | Handbrake |
| X / Square | Hold to block while unarmed | Brake/reverse |
| Y / Triangle | Use/talk/enter vehicle | Exit vehicle |
| LB / L1 | Crouch | Shoot |
| RB / R1 | Hold target tracking, armed or unarmed | Target |
| LT / L2 | Look behind | Look behind |
| RT / R2 | Map | Map |
| Right-stick click | - | Driving camera |
| D-pad up/down | Next/previous weapon | - |
| D-pad left/right | - | Cycle radio |
| Back/View/Select | Native P inventory action | Native P inventory action |
| Start/Menu | Pause; skip skippable videos | Pause; skip skippable videos |

Keyboard/mouse: **hold B to block while unarmed**; release to stop. Requires
on-foot gameplay and game focus. Avoid assigning another native action to B.

Menus: **A/Cross Select**, **Y/Triangle Back**, **X/Square Delete Game**.
Left stick/D-pad navigate; the controller-driven pointer is frozen in the save/load,
Profile and Tasks lists. Save naming requires a mouse. Map: right stick pans,
left stick up/down zooms, Y/Triangle exits. Release Y/Triangle after closing
a menu before pressing it again for a gameplay action.
The native P inventory screen retains the game's location restrictions.
Dialogue prompts use **A/Cross Accept**, **X/Square More Info** and
**X/Square Cancel/Close**, according to the active dialogue screen.

Lock-on uses native target selection and adapter-assisted camera tracking.
Release RB and press again to choose another target. It supports the fork,
suitcase, firearms recognized by the game's ranged-weapon class, and unarmed
fighting. The weapon crosshair's native vertical offset is compensated.
This is not a claim that the original PS2 lock-on handler was restored.

Controller artwork follows the active device, including mission/dialogue and
menu prompts. English and Spanish action/punch/kick/shoot/crouch labels are
replaced with icons while using a controller. Keyboard/mouse input returns
control to the native input path. See
[supported controllers](https://github.com/Tiger-Fury/RetroInput-Public/blob/main/docs/SUPPORTED_CONTROLLERS.md).

## Pedestrian and world fixes

`Torrente3Input.ini` controls these independently of controller support:

```ini
[Graphics]
Enabled=1
SmoothVisiblePedestrians=1
OffscreenRetentionSeconds=10
```

Living, visible pedestrians receive full-rate updates, removing native
distance-based low-rate animation scheduling while visible. The off-screen
distance-LOD retention window increases from 1.5 to 10 seconds. This reduces
objects disappearing during a quick camera turn; it is not permanent population
persistence. Far-distance cleanup, mission/script removals, population limits
and render culling remain native. Set `Enabled=0` to disable both graphics/world
changes while keeping controller support. A retention value of `0` preserves
the native timeout; the configurable maximum is 60 seconds.

## Compatibility and validation

The runtime checks the analyzed English executable's PE identity and hook bytes.
Reference executable SHA-256:
`206EF24D463255E38EB083B55CD03ED197BD079147389D01E25EAAC58966A292`.
Other executable builds have not been validated. The Spanish add-on uses this
same English executable, not the Spanish executable or its protection software.

I confirmed on-foot/driving/steering, menus/map, blocking, fork/suitcase/
unarmed tracking, crosshair alignment, keyboard B blocking, Select-icon spacing,
dialogue X close, Start video skip and the world changes in gameplay on
2026-12-04. In the Spanish test installation I also confirmed controls,
the dialogue encountered so far, Accept/More Info/Cancel icons and the remaining
translated controller-prompt substitutions. This does not verify every Spanish
mission, cinematic, voice line, minigame or save/load scenario.

The v1.1.1 build retains the earlier cleanup. I tested the map axes, Profile and Tasks navigation, and Y-button release gate in the English test installation. The Spanish add-on has not been separately retested with this update. All eight focused tests passed.

Eight focused test suites cover controls, map/menu geometry, fonts, English and
Spanish prompt substitution, unsupported-host rejection, camera math, world-hook
state preservation and video skipping. This is not exhaustive coverage of all
weapons, missions, Windows versions or controller models. Rumble and motion
controls are not implemented.

Packaged RetroInput ASI SHA-256:
`8ED6521C182AC060BC0723D7EBE97EDF322B469664247615E68148AD8DD0C588`.

## Credits and bundled components

These are independent projects bundled for convenience. Their authors retain
credit for their work; RetroInput does not claim authorship of these fixes.

| Component | Author / credit | Bundled version and files | Original project |
|---|---|---|---|
| RetroInput Torrente 3 adapter and integration | Tiger-Fury | v1.1.1, `Torrente3Input.asi` and INI | [RetroInput](https://github.com/Tiger-Fury/RetroInput-Public) |
| DXWrapper and D3D8 stub | **Elisha Riedlinger / elishacloud** and contributors | 1.9.8700.25, `dxwrapper.dll`, `d3d8.dll` and INI | [DXWrapper](https://github.com/elishacloud/dxwrapper) |
| D3D8-to-D3D9 translation used by DXWrapper | **Patrick Mours / crosire** and contributors | Included in DXWrapper | [d3d8to9](https://github.com/crosire/d3d8to9) |
| Ultimate ASI Loader | **ThirteenAG** and contributors | 9.7.4 Win32, `dinput8.dll` | [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) |
| Torrente 3: The Protector Widescreen/FOV Fix | **AlphaYellow** and contributors | v1.2, `Torrente3TheProtectorWidescreenFix.asi` and INI | [Source](https://github.com/alphayellow1/AlphaYellowWidescreenFixes/tree/main/source/fixes/Torrente3TheProtectorWidescreenFix) / [original download](https://community.pcgamingwiki.com/files/file/2641-torrente-3-the-protector-widescreen-fov-fix/) |
| Controller button artwork | **JulioCacko** | Embedded artwork; CC0 1.0 Universal | [Creator](https://juliocacko.itch.io/) / [CC0](https://creativecommons.org/publicdomain/zero/1.0/) |
| Original game and Spanish language resources | **Virtual Toys and the original rights holders** | Optional language-only conversion; original resources retain their ownership | Not authored by RetroInput or the display-fix authors |

The fix pack includes upstream licence notices in `Licenses`, covering these
projects and their listed dependencies. DXWrapper's notices include its
d3d8to9, Microsoft, Hooking.Patterns, Dear ImGui and MemoryModule components.
Source links and component provenance are included in `THIRD-PARTY-NOTICES.md`.
The Spanish add-on remains separate from the freely licensed third-party fixes;
its game resources are not relicensed under those projects' licences.
