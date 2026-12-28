# The Suffering: Ties That Bind - RetroInput v1.0.1

[Downloads and checksums](https://github.com/Tiger-Fury/RetroInput-Public/releases/tag/v1.0.1)

Native controller input, stick walking, automatic controller detection and console-style button prompts for the PC version of The Suffering: Ties That Bind.

## Downloads and installation

- **[RetroInput-The-Suffering-Ties-That-Bind-v1.0.1-Win32.zip](https://github.com/Tiger-Fury/RetroInput-Public/releases/download/v1.0.1/RetroInput-The-Suffering-Ties-That-Bind-v1.0.1-Win32.zip)**: includes `SufferingTTBInput.dll`, the 32-bit loader, its configuration and installation instructions.

1. Close the game and extract the ZIP to a separate folder.
2. Read the included **RetroInput-README.md** and copy the required files beside the game executable. Back up matching files before replacing them, and preserve existing fixes and loader settings.
3. Connect a [supported controller](SUPPORTED_CONTROLLERS.md) and launch the game normally. Keep the original keyboard and mouse bindings at their defaults.

To update or remove the adapter, close the game. Replace or remove `SufferingTTBInput.dll` as appropriate; only remove loader files if they were installed for RetroInput and are not used by another fix. See [installation and troubleshooting](INSTALLATION.md).

## Controls

Controller prompts use the shared platform image packs and switch artwork with
the active controller. Keyboard input retains the game's keyboard prompts.
Left stick uses arrow-key movement and right stick controls the camera.

| PlayStation / Xbox | Game input | Action |
|---|---|---|
| L3 / LS click | Left Ctrl | Crouch |
| R3 / RS click | F | Flashlight |
| Square / X | Enter | Interact |
| Cross / A | Space | Jump |
| Circle / B | Middle mouse | Secondary attack |
| Triangle / Y / Nintendo X (tap) | Q | Cycle weapons |
| Triangle / Y / Nintendo X (hold) | Z | Pick up |
| L1 / LB | C | Insanity |
| R1 / RB | X | Cycle thrown weapons |
| L2 / LT | Right mouse | Throw |
| R2 / RT | Left mouse | Attack |
| Options / Menu / Start | Escape | Pause |
| Create / Share / View / Back | 2 | Map |
| D-pad Up | 1 | First person |
| D-pad Down | R | Reload |
| D-pad Left | Numpad 4 | - |
| D-pad Right | Numpad 6 | - |

Tap the top face button to cycle weapons on release. Holding it for at least
300 milliseconds instead holds Z for pickup, without also cycling weapons.
Pickup instructions say "Hold". Menu Select uses Square / Xbox X / Nintendo Y;
Cancel uses Options / Start / Plus. Delete-save prompts remain keyboard-only.

Both Suffering games use radial stick walking: a 15% deadzone, walk-to-run above 48%, and run-to-walk below 42%, with a 250 ms walk-to-idle hold. See [stick walking and prompt settings](GLYPHS.md#stick-walking).

## Controller prompts and compatibility

Controller images follow the active controller; keyboard input restores native keyboard prompts. The adapter targets the 32-bit PC game, not its console versions. Compatibility with every executable build, Windows version and controller model is not guaranteed. Check the package notes for the tested build and use [supported controllers](SUPPORTED_CONTROLLERS.md) as a guide.

If images display incorrectly, controller input can remain enabled while inline glyphs are disabled with `RETROINPUT_INLINE_GLYPHS=0`. See [prompt settings and renderer diagnostics](GLYPHS.md#settings) for artwork overrides and troubleshooting.

## Credits

- **Tiger-Fury** — RetroInput game adapter and framework.
- **[ThirteenAG](https://github.com/ThirteenAG)** — [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), bundled for automatic loading.
- **[JulioCacko](https://juliocacko.itch.io/)** — controller button artwork.

[Back to supported games](SUPPORTED_GAMES.md)
