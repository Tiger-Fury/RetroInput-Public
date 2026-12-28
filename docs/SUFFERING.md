# The Suffering - RetroInput v1.0.1

[Downloads and checksums](https://github.com/Tiger-Fury/RetroInput-Public/releases/tag/v1.0.1)

Native controller input, stick walking, automatic controller detection and console-style button prompts for the PC version of The Suffering.

## Downloads and installation

- **[RetroInput-The-Suffering-v1.0.1-Win32.zip](https://github.com/Tiger-Fury/RetroInput-Public/releases/download/v1.0.1/RetroInput-The-Suffering-v1.0.1-Win32.zip)**: includes `SufferingXInput.dll`, the 32-bit loader, its configuration and installation instructions.

1. Close the game and extract the ZIP to a separate folder.
2. Read the included **RetroInput-README.md** and copy the required files beside the game executable. Back up matching files before replacing them, and preserve existing fixes and loader settings.
3. Connect a [supported controller](SUPPORTED_CONTROLLERS.md) and launch the game normally. Keep the original keyboard and mouse bindings at their defaults.

To update or remove the adapter, close the game. Replace or remove `SufferingXInput.dll` as appropriate; only remove loader files if they were installed for RetroInput and are not used by another fix. See [installation and troubleshooting](INSTALLATION.md).

## Controls

| Action | PlayStation | Xbox-style |
|---|---|---|
| Movement / camera | Left / right stick | Left / right stick |
| Jump | Cross | A |
| Reload | Circle | B |
| Use / save / load | Square | X |
| Insanity | Triangle | Y |
| Attack / throw or alt fire | R2 / L2 | RT / LT |
| First person / health | L1 / R1 | LB / RB |
| Flashlight / inventory | D-pad Down / Up | D-pad Down / Up |
| Inventory navigation | D-pad Left / Right | D-pad Left / Right |
| Cancel | Options / Start | Start / Menu |
| Map | Create / Share / Select | View / Back |
| Keyboard V / B actions | L3 / R3 | Left / right stick click |

VX-2 uses Start and Select text labels with the current PS4 artwork pack.

Both Suffering games use radial stick walking: a 15% deadzone, walk-to-run above 48%, and run-to-walk below 42%, with a 250 ms walk-to-idle hold. See [stick walking and prompt settings](GLYPHS.md#stick-walking).

## Controller prompts and compatibility

Controller images follow the active controller; keyboard input restores native keyboard prompts. The adapter targets the 32-bit PC game, not its console versions. Compatibility with every executable build, Windows version and controller model is not guaranteed. Check the package notes for the tested build and use [supported controllers](SUPPORTED_CONTROLLERS.md) as a guide.

If images display incorrectly, controller input can remain enabled while inline glyphs are disabled with `RETROINPUT_INLINE_GLYPHS=0`. See [prompt settings and renderer diagnostics](GLYPHS.md#settings) for artwork overrides and troubleshooting.

## Credits

- **Tiger-Fury** — RetroInput game adapter and framework.
- **[ThirteenAG](https://github.com/ThirteenAG)** — [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), bundled for automatic loading.
- **[JulioCacko](https://juliocacko.itch.io/)** — controller button artwork.

[Back to supported games](SUPPORTED_GAMES.md)
