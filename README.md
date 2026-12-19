<p align="center"><img src="docs/dot.png" width="64" alt="DE ENGINE logo"></p>
<h1 align="center">DE ENGINE</h1>
<p align="center">A native 2D game editor and runtime for Windows, built in C++20.</p>
<p align="center">
  <a href="https://github.com/Dandusnehith/DE-ENGINE/releases/download/v0.3.0/DE-ENGINE-Windows-x64-v0.3.0.zip"><strong>Download Windows x64</strong></a>
  &nbsp; · &nbsp; <a href="https://dandusnehith.github.io/DE-ENGINE/">Website</a>
  &nbsp; · &nbsp; <a href="https://dandusnehith.github.io/DE-ENGINE/guide.html">Getting started</a>
  &nbsp; · &nbsp; <a href="https://github.com/Dandusnehith/DE-ENGINE/releases/tag/v0.3.0">Release notes</a>
</p>

![Sunfall Relay open in DOT ENGINE EDITOR, with the Courier selected and its transform visible](docs/screens/scene.png)

**DE ENGINE** (DOT ENGINE) lets you build a level, script its behavior and export a standalone game from the same workspace. The included *Sunfall Relay* platformer has two implementations: a typed Visual Flow graph and a Lua script. Open either one to see how input, ground contact, jumping and pickups work together.

## Run the Windows build

1. Download the [0.3.0 ZIP](https://github.com/Dandusnehith/DE-ENGINE/releases/download/v0.3.0/DE-ENGINE-Windows-x64-v0.3.0.zip) and **extract the entire folder**, or use the [per-user installer](https://github.com/Dandusnehith/DE-ENGINE/releases/download/v0.3.0/DE-ENGINE-Setup-x64-v0.3.0.exe).
2. Start `DOT ENGINE HUB.exe`. Choose **New project → Platformer**, select Visual Flow or Lua, and save outside the application directory.
3. Press **F5** to play. Move with **A/D**, jump with **Space**, and stop with **Shift+F5**. Use **Ctrl+B** to export into a new folder. Distribute that whole folder.

Existing `.dotproj` files can also be opened with `DOT ENGINE EDITOR.exe`. The target is Windows 11 x64 with an OpenGL 3.3 driver for the standalone player. No compiler or separate Qt installation is needed to run the ZIP.

## In the editor

| Scene and gameplay | Scripting and preview |
| --- | --- |
| Tile brush, sprite sheets, pixel editing and linked prefab variants | 84 registered Visual Flow operations with typed pins and tick breakpoints |
| Box2D bodies, sensors, particle emitters and WAV sources | Lua 5.4 callbacks with shared variables, inventory and save slots |
| Camera follow, parallax, text and score HUDs | Isolated Play sessions, physics overlay and single-tick stepping |

<p>
  <a href="docs/screens/flow.png"><img src="docs/screens/flow.png" width="49%" alt="Visual Flow graph for the player's jump"></a>
  <a href="docs/screens/code.png"><img src="docs/screens/code.png" width="49%" alt="The corresponding Lua movement script"></a>
</p>

See the [field guide](https://dandusnehith.github.io/DE-ENGINE/Manual.html), [node reference](docs/Nodes.md) and [compiled node example](docs/NativeNodes.md). This early release targets one main scene, horizontal sprite sheets and Windows Release exports. [Known limitations](RELEASE_NOTES.md#scope-and-limitations) are documented alongside the download.

## Game templates

The repository ships 23 editable, playable template projects: the original Sunfall Relay platformer (Visual Flow and Lua), the Mosslight Post, Vesper Run and Orbit Warden showcase games, and 20 additional workshop games (Prism Break, Copper Rally, Orchard Coil, Driftwell, Moon Lander, Signal Steps, Tidekeeper, Ember Watch, Switchyard, Paper Trail, Constellation, Pair Garden, Lantern Leap, Meteor Loom, Pocket Billiards, Clockwork Pinball, Harbor Stack, Chalk Courier, Glassworks and Foundry Shift). Open a template from the Hub's game templates dialog or from `templates/catalog.json`.

## Build from source

Install Qt **6.12.1** (`mingw_64`), MinGW **15.1** x64, Ninja and CMake **3.28+**. In PowerShell:

```powershell
git clone https://github.com/Dandusnehith/DE-ENGINE.git
cd DE-ENGINE
powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1 -Qt C:\Qt
```

The script configures Release, builds the applications and runs CTest. Binaries go to `%TEMP%\opencode\dot-build\bin`. The UI and player tests need an interactive desktop, graphics driver and audio endpoint. See [build and packaging instructions](BUILD_INSTRUCTIONS.md) for custom paths and archive verification.

| Directory | Responsibility |
| --- | --- |
| `engine/` | Shared simulation, project I/O, rendering, scripting, gameplay data and export |
| `desktop/` | Qt Widgets Hub and Editor, scene canvas, graph and code views |
| `player/` | SDL3 window and input, OpenGL presentation and game loop |
| `templates/` · `sdk/` | Platformer source assets and a native node example |
| `tests/` · `tools/` | Automated checks, artwork generation, packaging and dependency audits |
| `docs/` | GitHub Pages, developer documentation and real application screenshots |

## Credits and licenses

Created by **Dandusnehith** at **DS_DEX_DEV Studios**. The project uses Qt 6.12.1, SDL 3.2.28, Box2D 2.4.1, Lua 5.4.8 and SQLite through Qt. See [license and attribution information](LICENSES.md) for the studio's terms and third-party notices.
