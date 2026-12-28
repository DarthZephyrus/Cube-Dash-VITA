# CubeDash for PS Vita

CubeDash is a native C++ port of Zephyr's 2021 Unity game. Steer the red cube through gaps in the obstacles and stay on the track. The game moves forward automatically and targets 60 FPS at 960 × 544.

![CubeDash on the runway](sce_sys/pic0.png)

## Play v1.1.3

- **Main Mode** has ten handcrafted courses. Clear each one to unlock the next, from First Light through Last Horizon.
- **Classic Mode** keeps the four original Unity layouts available from the start.
- **Settings** lets you choose the D-pad, left stick or both, adjust the stick dead zone and set menu sound volume. Select How to Play for the controls.

| Action | Input |
| --- | --- |
| Steer | Left stick or D-pad |
| Navigate and select | D-pad and Cross, or tap the front screen |
| Back | Circle |
| Pause or resume | Start |
| Restart the current level | Triangle |

## Install

Download the VPK from [Releases](https://github.com/DarthZephyrus/Cube-Dash-VITA/releases), transfer it to a homebrew-enabled Vita and install it with VitaShell. The vitaGL renderer requires the Vita shader compiler runtime (`libshacccg.suprx`), which is not included.

Version 1.1.3 uses title ID `CDSH00006` and Vita package version `01.13`. It can coexist with earlier builds. On first launch it looks for a valid save from v1.1.2, v1.1.1 or v1.1, in that order. Unlocks and settings are saved under `ux0:data/CubeDash113/`. Older save files remain untouched.

## Build from source

Use a Linux shell with GNU Make, a C++17-capable VitaSDK toolchain and the VitaSDK packaging tools on PATH. Install the Vita development libraries for mathneon, vitashark, SceShaccCgExt, taiHEN stubs, libzip and zlib. The Makefile also links VitaSDK system stubs.

```sh
export PATH="$VITASDK/bin:$PATH"
make -j4
```

The package is written to **`build/CubeDash-1.1.3.vpk`**. The build compiles the bundled vitaGL sources locally with the legacy pipeline enabled and the boot splash disabled. It does not install a library into VitaSDK. The checked-in course tables and LiveArea assets are sufficient to build the game without Unity or Python.

| Command | Purpose |
| --- | --- |
| `make test` | Run desktop logic tests and D-pad route simulations using host g++ |
| `make preview` | Render desktop menu previews under `build/previews/` using Python 3, g++ and Mesa EGL/OpenGL |
| `make campaign` | Regenerate the two Main Mode tables in `src/` from `tools/campaign.py` with Python 3 |
| `make artwork` | Regenerate package PNGs in `sce_sys/` from `artwork/` with host g++ and libpng16 |
| `make clean` | Remove local build output |

The desktop tests exercise collision handling, save recovery, unlocks, navigation and both campaigns. Route tests use full left, full right or neutral input held for 100 or 150 ms. The previews use the fallback renderer and example progress. Test on a Vita for shader appearance, touch, audio and frame pacing.

## Roadmap

- [x] Native port with four Classic courses and Vita controls
- [x] Animated menu, settings, touch navigation and persistent progress
- [x] Ten-course Main campaign and full-screen completion menus
- [ ] v1.2 Arcade update with Endless Mode, increasing difficulty and high scores for Endless runs
- [ ] Explore collectible coins, cube skins and trails

Future items are planned. See the [changelog](CHANGELOG.md) for what shipped.

## Credits and licensing

Zephyr created the original Unity game. The native port was developed with OpenAI Codex. Thanks to the VitaSDK community and Rinnegatamante and the vitaGL contributors.

Original CubeDash source is covered by the [MIT license](LICENSE). Bundled vitaGL is distributed under the [GNU LGPL](gl/COPYING.LESSER) with the [GPL text](gl/COPYING). The repository also includes [COPYING](COPYING) and [COPYING.LESSER](COPYING.LESSER). Third-party code retains its own notices and license terms.
