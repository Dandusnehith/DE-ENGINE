# DOT ENGINE • engineering ledger

## 0 / 1 — audit and boundaries
Empty workspace on Windows 11 x64 build 26300, Core Ultra 9 285H, 32 GiB RAM,
62.8 GiB disk free. Existing Qt 6.12.1 MinGW 15.1 x64, Ninja, CMake 4.4.4,
Git, Python 3.15 + Pillow 13.0.0. No Inno on PATH: downloaded 6.7.3,
verified against the winget manifest, scoped to temporary tools. No Windows
guest in the local VM directory. Separate clean-machine acceptance pending.

## Architecture
Two Qt Widgets applications. Hub owns the recent list and project creation;
Editor owns an editable scene and opens an isolated Game session on Play.
The SDL player and Editor link the same static core: Project IO → scene/component
records → fixed-tick world (Box2D, Lua and Flow) → presentation and sound.
No widget dependencies in core. Publish stages the player, dynamic dependencies
and project resources in a new directory. No C++ compiler needed on the player PC.

Format 1: .dotproj is a manifest, Scenes/Main.dotScene stores ordered entities,
Settings/assets.json maps persistent IDs to files, Scripts/*.lua and
VisualScripts/*.dotGraph hold behaviors. Cache is disposable. Entity coordinates
are centre-based virtual pixels, +Y down; simulation uses metres internally.

Verification policy: record test scope, regressions and next steps here.
Neither a successful compile nor a generated template counts as interactive acceptance.

## 2 — storage checkpoint
Release build succeeded. `project_io` passed with real temporary files: creation
in a path with spaces, scene round trip, rename by stable asset ID, PNG decode,
SQLite index, path traversal rejection, duplicate creation protection. CMake
initially included Box2D's demo targets; forced both upstream cache flags off.

## 2b / 6–8 — shared simulation before UI
Release CTest 3/3. Both Sunfall Relay variants ran fixed steps for gravity,
contact normals, horizontal motion, sensor pickup, one score increment, particles,
jump, landing and a pixel difference on the rendered HUD. Source scene stayed
unchanged. Additional assertions cover invalid data pins, Vector2 movement,
Lua → Flow variable writes and runaway Lua interruption. Audio disabled in
these tests. Templates and their art are original; tools/art.py regenerates art.
