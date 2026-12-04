# Torrente 3 fix pack: component credits and source availability

The bundled third-party binaries are unmodified copies from the working test
installation. Their INI files are the tested game-specific configuration.
These components are independent of the RetroInput adapter.

- **DXWrapper 1.9.8700.25** (`dxwrapper.dll` and `d3d8.dll`): Elisha Riedlinger
  (elishacloud) and contributors. https://github.com/elishacloud/dxwrapper
  Full upstream notices: `TORRENTE3-Licenses/DXWrapper.txt`. These cover the primary
  project and d3d8to9 (Patrick Mours), Microsoft Detours/DirectXMath,
  Hooking.Patterns, Dear ImGui (Omar Cornut) and MemoryModule (fancycode).
  Source, including the MPL-2.0 MemoryModule component, is available from
  https://github.com/elishacloud/dxwrapper and
  https://github.com/fancycode/MemoryModule .
- **Ultimate ASI Loader 9.7.4 Win32** (`dinput8.dll`): ThirteenAG and contributors.
  Source: https://github.com/ThirteenAG/Ultimate-ASI-Loader/tree/v9.7.4 .
  MIT licence: `TORRENTE3-Licenses/Ultimate-ASI-Loader.txt`; miniz dependency notices:
  `TORRENTE3-Licenses/Ultimate-ASI-Loader-miniz.txt`.
- **Torrente 3: The Protector Widescreen/FOV Fix v1.2**: AlphaYellow and
  contributors. https://github.com/alphayellow1/AlphaYellowWidescreenFixes
  MIT licence: `TORRENTE3-Licenses/AlphaYellow-Widescreen-Fix.txt`. Included dependency
  notices cover inipp (Matthias C. M. Troffaes), SafetyHook (cursey and optional
  MSVC-hack contributors), spdlog (Gabi Melman) and bundled fmt (Victor Zverovich).
  Full notices in the matching `TORRENTE3-Licenses/AlphaYellow-*.txt` files are authoritative.
- **Controller artwork**: JulioCacko, https://juliocacko.itch.io/ .
  CC0 1.0 Universal: https://creativecommons.org/publicdomain/zero/1.0/ .
  Embedded in RetroInput; credit is retained here and on the game-specific page.

RetroInput adapter and game-specific integration: Tiger-Fury,
https://github.com/Tiger-Fury/RetroInput-Public .

The optional Spanish add-on contains language resources from Torrente 3 by
Virtual Toys and the original rights holders. Those resources are not authored
by RetroInput, Elisha Riedlinger, ThirteenAG, AlphaYellow or JulioCacko, and are
not covered by the bundled open-source licences. No original game executable,
full game archive, DRM driver or protection launcher is included in either ZIP.
