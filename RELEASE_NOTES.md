# DE ENGINE 0.1.0 · Windows x64

This first release includes two native applications: **DOT ENGINE HUB** for projects and **DOT ENGINE EDITOR** for authoring. Both the Editor preview and the standalone game player use the same C++ simulation.

### Start here

1. Download **DE-ENGINE-Windows-x64-v0.1.0.zip** from Assets. Use **Extract All** and keep the directory intact.
2. Launch `DOT ENGINE HUB.exe`. Create a Platformer project with Visual Flow or Lua in a separate writable folder.
3. Press **F5**, move with **A/D**, jump with **Space**, and collect the four cells. **Shift+F5** stops preview. **Ctrl+B** exports a game folder.

**Requirements:** Windows 11 x64. The exported player requires an OpenGL 3.3 Core driver. No compiler or separate Qt installation is required.

For Start Menu shortcuts and optional `.dotproj` associations, use `DE-ENGINE-Setup-x64-v0.1.0.exe` instead. Setup installs for the current Windows user. Re-running it restores missing program files.

### In this build

- Dockable scene editor, Inspector, linked prefabs and variants, tile brush, layered pixel editing and sprite-sheet preview.
- 84 Visual Flow operations with typed connections, validation and tick breakpoints, plus Lua 5.4 with per-entity state.
- Fixed-step Box2D simulation, WAV playback, particle emitters, a score HUD and versioned gameplay saves.
- Windows x64 Release export with a standalone SDL3 player, runtime dependencies and a build report.

### Verification

All nine automated tests passed in a clean Release build. The extracted ZIP was tested in a separate folder with spaces and a Windows-only PATH. The Hub opened the Editor; the authoring harness created and saved gameplay using each scripting system. Both exported games completed a 110-frame replay with contact, jump and pickup checks. These tests ran on a Windows 11 development machine, not a clean OS image.

### Scope and limitations

The current workflow targets one main scene, horizontal sprite sheets, box and circle colliders, WAV audio and Windows Release builds. The renderer composites 2D artwork on the CPU and presents the game with OpenGL. Visual Flow supports acyclic graphs, not unrestricted loops. Compiled custom nodes require rebuilding the Editor and player. The binaries are unsigned. Back up projects before editing.

### File integrity

Windows ZIP · **18,576,553 bytes** · SHA-256:
`fb4558f45bbd84104076cb1d393379e6a5735e32cf880ad0b1bb25982a7932f3`

Windows installer · SHA-256:
`3b450e0bf3a44032d95dfa4bb6576206b9b88589433e458fca7c4b653c8341cc`

`RELEASE-MANIFEST.md` lists each distributed file and checksum. `qtbase-6.12.1-source.tar.gz` is the separate Qt source archive for licensing and rebuilds, not a runtime dependency.

Created by Dandusnehith · DS_DEX_DEV Studios
