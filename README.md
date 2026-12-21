# 𝘿𝙀 𝙀𝙉𝙂𝙄𝙉𝙀

A native 2D game editor and runtime for Windows, built with C++20, Qt 6.12.1, SDL 3.2, Box2D, and Lua 5.4.

## Overview

DE ENGINE lets you build a level, script its behavior in Visual Flow graphs or Lua, and export a standalone Windows build — all from the same workspace. The editor includes a searchable template gallery, a full workshop menu for scene manipulation, and a player that supports replay and recording.

## Version

**0.4.0** — beginner-friendly Visual Flow recipes and node discovery, batch authoring, 25 Hub templates, and a verified side-by-side updater. See `docs/Release-0.4.md` and the website's Visual Flow tutorial.

## Game Templates

**New: Clover Cottage** — an untimed cozy garden. Plant, water and gather six flowers, then deliver a bouquet to the cottage. Find it in Hub → Templates → Cozy. Arrow keys select, Space interacts, Q pauses, R restarts, and M toggles sound. Editable Lua, original artwork, and gameplay regression tests are included.

The engine ships with **23 playable, editable template projects**. Open any template from the Hub → Game templates dialog, press **F5** to play, and edit the Lua script to make it your own.

### Showcase Games (included since 0.2.0)

| Template | Genre | Description |
|---|---|---|
| **Mosslight Post** | Woodland puzzle | 18 grid routes, undo stack, hints, parity solver |
| **Vesper Run** | Sunset time trial | Three time-trial courses, perspective road, energy boost |
| **Orbit Warden** | Space shooter | Nine waves, three bosses, assisted aim, upgrade screen |

### Workshop Games (v0.3.0)

| Template | Genre | Description | Controls |
|---|---|---|---|
| **Prism Break** | Arcade | Clear a wall of glass with a paddle and ball. | Left/Right: paddle, Space: launch |
| **Copper Rally** | Arcade | Play a seven-point rally against a measured opponent. | Up/Down: paddle |
| **Orchard Coil** | Grid | Grow a snake through twelve fruit without crossing its tail. | Arrow keys: turn |
| **Driftwell** | Grid | Rotate falling shapes and clear six rows. | Left/Right: move, Up: rotate, Down: fall, Space: drop |
| **Moon Lander** | Physics | Manage fuel and inertia to land softly on the pad. | Left/Right: thrust, Space/Up: lift |
| **Signal Steps** | Rhythm | Follow a fixed chart and hit the beat in four lanes. | Arrow keys: play the matching lane |
| **Tidekeeper** | Simulation | Hook five fish and manage line tension as you reel them in. | Up/Down: depth, Space: hook, Hold Up: reel |
| **Ember Watch** | Strategy | Build and upgrade towers across three threatened lanes. | (per-template) |
| **Switchyard** | Puzzle | Rotate elbow and straight tiles to connect the terminals. | (per-template) |
| **Paper Trail** | Maze | Find three keys and follow the corridors to the exit. | (per-template) |
| **Constellation** | Memory | Watch a light pattern and repeat ten growing rounds. | (per-template) |
| **Pair Garden** | Memory | Uncover eight matching pairs at your own pace. | (per-template) |
| **Lantern Leap** | Runner | Clear twenty hurdles with timed jumps and quick landings. | (per-template) |
| **Meteor Loom** | Physics | Coast through a moving asteroid field to retrieve ten beacons. | (per-template) |
| **Pocket Billiards** | Physics | Set the angle, charge a shot and pocket five balls. | (per-template) |
| **Clockwork Pinball** | Physics | Launch, flip and ricochet off bumpers to reach 1200. | (per-template) |
| **Harbor Stack** | Timing | Drop twelve slabs and keep the overlap as your tower narrows. | (per-template) |
| **Chalk Courier** | Strategy | Plan a circuit through ten stops and minimize the distance. | (per-template) |
| **Glassworks** | Puzzle | Slide fifteen numbered tiles into reading order. | (per-template) |
| **Foundry Shift** | Timing | Route thirty cargo crates into their matching bins. | (per-template) |

Each template is a complete project with original geometric cover art, a commented Lua script, `README.md`, and `TEMPLATE-LICENSE.txt`. Templates are opened from the Hub library or `templates/catalog.json`.

## 30 Editor Workflows

All accessible from the **Workshop** menu in the editor:

### Selection & Transformation
1. **Copy objects** — duplicate selected entities with new identities and resource checks
2. **Paste objects** — paste previously copied entities into the scene
3. **Align left/right/top/bottom/centres** — position selection relative to bounds or each other
4. **Distribute X/Y** — equally space selection horizontally or vertically
5. **Numbered rename** — prefix selection with an incrementing number (e.g., "Enemy 01", "Enemy 02")
6. **Lock selection** / **Unlock all** — lock selected entities' transforms
7. **Invert selection** — select everything currently unselected
8. **Bring to front / Send to back** — adjust layer ordering

### Mirror & Rotation
9. **Mirror selection** — flip horizontally (mirrors sprite flip flag)
10. **Quarter turn** — rotate 90° clockwise (normalizes angle mod 360)
11. **Snap to grid** — align selected entities to the tile grid

### Appearance Tools
12. **Apply appearance** — copy the active object's angle, opacity, and flip to selection
13. **Reset appearance** — reset rotation to 0, opacity to 1, flip to false

### Viewport & Diagnostic Tools
14. **Frame selection** — camera focuses on selected entities
15. **Safe-area guides** — toggle title/action safe-region overlays
16. **Scene rulers** — toggle scene-coordinate rulers in the viewport
17. **Capture PNG** — save current frame or scene as PNG (Ctrl+Shift+E)
18. **Validate project** — check all assets, graphs, Lua compilation, and scene data integrity
19. **Asset usage** — inspect which entities reference each asset; flag unused resources
20. **Project statistics** — display total entities, scripts, images, byte sizes, and contact/contact counts
21. **Asset grid mode** — switch files list between Icon and List mode with customizable icon size
22. **Scene snapshots** — save and restore named scene states (selection, camera, entity states)
23. **Quarter-speed slow motion** — run gameplay at 25% speed for inspection (does not change game settings)
24. **Game values watch** — inspect shared gameplay values (score, health, custom vars) during Play
25. **Mute preview** — toggle preview audio without changing game settings
26. **Focus mode** — hide all docks for an uncluttered viewport; restore on toggle off

### Playback & Recording
27. **Record input** — during Play, records every frame's key state and mouse clicks; stopping writes `Builds/Recorded input.json` for later replay
28. **Input replay** — exported `Recorded input.json` can be loaded by the player with `--replay <file>` or `--output <dir>`

### Camera & Display
29. **Toggle scene-coordinate rulers** — display grid coordinates in the viewport

## Engine Features

- **Visual Flow**: Node-based graph scripting with pins, breakpoints, and replay support
- **Lua scripting**: Full game logic in `Scripts/Game.lua`; all templates include commented scripts
- **Fixed-tick simulation**: Box2D physics at 60 Hz; deterministic across runs
- **Preview mute**: Audio can be muted during Play without affecting game settings
- **Input recording & replay**: Capture per-frame key/click state; replay with `--replay <file>` or `--output <dir>`
- **Project validation**: Isolated sandbox validation before export; checks Lua, graphs, assets, scene data
- **Save directory isolation**: `World` constructor accepts `saveDirectory`; per-project saves kept separate
- **Preview audio does not change game settings** — mute toggle is independent
- **Searchable Hub template gallery**: Genre filter, search box, favorite support, driven by `templates/catalog.json`
- **23 templates** with original art, music, levels, and fully commented Lua

## Building & Publishing

### From Source

```powershell
# Build
powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1 -Build "$env:TEMP\opencode\de-v030"

# Package release (creates ZIP, installer, manifest, report)
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package.ps1 -Build "$env:TEMP\opencode\de-v030"
```

### Release Output

The `DOT_ENGINE_RELEASE` directory contains:

- `Applications/DOT ENGINE HUB.exe` — project manager and template browser
- `Applications/DOT ENGINE EDITOR.exe` — level editor with Workshop menu
- `Applications/Player.exe` — standalone game runner (supports `--replay`, `--output`)
- `DOT ENGINE Setup.exe` — per-user installer with Start Menu shortcuts
- `DE-ENGINE-Windows-x64-v0.3.0.zip` — full distribution archive
- `RELEASE-MANIFEST.md` — SHA-256-verified file list and sizes
- `BUILD-REPORT.md` — packaging checks, import resolution, CRC verification
- `Templates/` — all 23 template projects with `.dotproj`, `Assets/`, `Scripts/`, `README`, `TEMPLATE-LICENSE`
- `Documentation/User Manual/` — guide.html, index.html, screens, and `Release-0.3.md`
- `SDK/` — headers, libraries, documentation for integrating the runtime

### Verification

Fresh Release build passes **32/32 CTest cases**:

- Project I/O, platformer simulation (Flow + Lua), standalone exports (both modes)
- Workspace UI automation, gameplay saves
- Authoring workflows for Flow and Lua
- One load/simulate/render test per template (23 templates)

## Template License

Every template includes a `TEMPLATE-LICENSE.txt` file. Templates are **learning-sized games with original artwork and audio**. They are explicitly **not** Steam-certified products and should not be distributed as commercial products without reviewing the license terms. See `LICENSES.md` for third-party attributions (Qt, SDL, Box2D, Lua, etc.).

## Controls

Per-template controls are listed in each template's `README.md`. Common controls across many templates:

- **Arrow keys** — movement/direction
- **Space** — primary action (launch, jump, shoot, interact)
- **Z** — undo (where present)
- **H** — hint (where present)
- **R** — reset/restart
- **Q** / **M** — pause / mute

## Directory Layout (after build)

```
DOT_ENGINE_RELEASE/
├── Applications/
│   ├── DOT ENGINE HUB.exe
│   ├── DOT ENGINE EDITOR.exe
│   └── Player.exe
├── Templates/
│   ├── Mosslight Post/  (and 22 more)
│   │   ├── Mosslight Post.dotproj
│   │   ├── Settings/assets.json
│   │   ├── Scenes/Main.dotScene
│   │   ├── Scripts/Game.lua
│   │   ├── Assets/
│   │   ├── README.md
│   │   └── TEMPLATE-LICENSE.txt
├── Runtime/
│   ├── Player.exe
│   ├── SDL3.dll, Qt6*.dll
│   └── Libraries/
├── Installer/
│   └── DOT ENGINE Setup.exe
├── Documentation/
│   ├── User Manual/
│   └── Release-0.3.md
├── RELEASE-MANIFEST.md
├── BUILD-REPORT.md
└── DE-ENGINE-Windows-x64-v0.3.0.zip
```

## Getting Started

1. **Download** the Windows x64 ZIP or run the installer
2. **Launch** `DOT ENGINE HUB.exe`
3. **Choose** **Game templates** from the sidebar
4. **Select** a template (Mosslight Post, Vesper Run, Orbit Warden, or any of the 20 workshop games)
5. **Save** your project outside the application folder
6. **Press F5** to play; edit the Lua script to make it your own
7. **Press Ctrl+B** to export a standalone game folder
8. **Distribute** the whole output folder — players don't need the Editor or a compiler

## Support & Limits

- Templates are learning-sized (typically one main scene, CPU-composited 2D artwork)
- No Steamworks integration yet; clean-machine validation is ongoing
- Advanced features (animation studio, runtime extension loading, clean Windows machine validation) remain open goals
- All source changes are tracked in git; the `main` branch reflects v0.3.0

---
*DE ENGINE · Copyright DS_DEX_DEV Studios · Generated 2026*
