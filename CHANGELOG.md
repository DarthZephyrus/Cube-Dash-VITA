# CubeDash changelog

## v1.1.3

Changes since [v1.02](https://github.com/DarthZephyrus/Cube-Dash-VITA/releases/tag/v1.02).

### Campaigns

- Added ten handcrafted Main courses with sequential unlocks, distinct obstacle arrangements and individual color palettes.
- Kept the four original courses independently selectable in Classic Mode.
- Added separate level selectors and clear indicators for both modes.
- Added full-screen level and campaign completion pages. Choose Next Level, Retry Level, Levels or Main Menu after a clear. The final course omits Next Level.

### Controls and presentation

- Redesigned the main menu around an animated track and added front touchscreen navigation.
- Added a progress bar, level indicator, screen transitions and a battery indicator on pause.
- Added Triangle restart, adjustable menu clicks, steering options, stick dead zone settings and in-game instructions.

### Saves and packaging

- Added persistent settings and course unlocks, alternating save slots and import from earlier v1.1 builds.
- Preserved the LiveArea artwork and kept earlier installations separate with title ID CDSH00006.
- Updated the source build to compile bundled vitaGL and keep build outputs in build/.
- Added desktop regression tests, campaign route checks and preview tools.

## v1.02

- Native PS Vita port of the original four levels with automatic forward movement, obstacle collisions, level progression and pause controls.
- Added CubeDash bubble and LiveArea artwork, launch gate and splash screen.
- Prevented a held launch button from selecting Play on startup and disabled the vitaGL opening splash.
