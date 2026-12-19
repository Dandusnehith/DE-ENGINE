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

## 3 / 5 / 11 — Hub binary and independent game packaging
MinGW windres failed on a source path containing spaces. Isolated the icon
object from include paths and rebuilt successfully. CTest 5/5: the two new
tests staged clean x64 Release folders with spaces, moved the source project,
reduced PATH to Windows directories, launched each EXE in its output directory,
and verified a 110-frame input replay including GL readback, contact, jump,
score and no audio error messages. Input injected at the runtime action layer.
This is not a clean Windows VM test. Hub → Editor still pending here.

## 4 / 7–9 — native editor
First UI run failed: undoing Duplicate lost selection, so Delete did nothing.
Undo/redo now restores selection with the scene. Release CTest 6/6 on retry.
The Qt UI test uses actual controls for entity creation, naming, sprite/body/
shape assignment, save/reload, duplicate/undo/delete, painting a tile, opening
both code and graph tabs, Play/Pause/Step/Resume/input/Stop and scene isolation.
Inspected the scene, graph, code and play screenshots. This uses pre-authored
graphs; full interactive graph authoring acceptance is still separate.

## 11 / 13 / 14 — first installation checkpoint
Inno Setup 6.7.3 built the installer. `tests/install.ps1` succeeded on the
development Windows 11 profile in `DE install d07ca366\Program Files\DOT ENGINE`:
Start Menu targets, HKCU association and quoting, rerun restoring the player,
UI Automation click New project → Create and open, installed Hub starting
installed Editor for QA Platformer, closing, reopening directly and uninstall
with project preserved. The test used default resolution and Flow, not a clean
VM. The packaged Flow and Lua examples each reported OpenGL 3.3.0, 110 frames,
contact=true, score=1, minY=204.800064, no audio error messages.

## 10 — gameplay data
Release CTest 7/7. New test creates named numeric collections in Flow, stores
shared inventory, quest stage, health and a global in slot 3, loads the slot in
a fresh Lua game and checks the resulting HUD string. An incompatible save
reports an error and preserves the live data. Publish validation redirects
its save directory to a temporary folder.

## 13 — authored projects, not just template playback
Release CTest 9/9. Both new Qt authoring tests remove the original player,
pickups and counter from a temporary platformer. They use the normal import
dialog, entity actions and Inspector; create a fresh graph pair via the node
browser and connect pins by mouse, or write a new Lua pair in Code Studio;
then create the HUD, step gameplay, save, reopen and publish. The standalone
EXEs receive the same input replay. The harness calls the publishing service
directly rather than interacting with Explorer. Initial acceptance is automated
and split between Qt Test, Windows UI Automation and runtime replay.

## 0.1.0 — Windows distribution checkpoint
Added prefab variants and override propagation, camera follow and parallax,
sprite tinting, configurable particle emission, pixel drawing and source-level
extension tests. Inspector undo exposed an implicit-sharing mistake: taking
a mutable entity reference before checkpointing let the change leak into the
snapshot. Acquire the write reference after checkpointing. The same fix was
applied to node dragging. A fresh Release build passed 9/9 tests.

The ZIP contains 44 files and 14 AMD64 PE images. CRC, byte comparisons,
DLL imports and component attribution were checked. The first archive harness
lost the child exit status despite a successful replay; switched to synchronous
execution with explicit status and replay assertions. The archive then passed
Hub, Editor, dependency path, authoring, direct reopen and exported game
checks for both languages with a Windows-only PATH. The initial installer left
empty .dotproj registry keys after uninstall. Added empty-key cleanup.
The rebuilt setup passed the install, repair, Start Menu, association, both
authoring paths, direct reopen, uninstall, empty-key removal and project
preservation checks. Website checked at 320, 390, 768, 1024 and 1440 px.

## 0.1.0 — publication verification
The [Windows release](https://github.com/Dandusnehith/DE-ENGINE/releases/tag/v0.1.0)
points to `5cf02a3b4007e8321c2e615445675e8464e84c18`. Both public downloads
returned HTTP 200 and matched the tested files by SHA-256:

| Download | Bytes | SHA-256 |
| --- | ---: | --- |
| Windows x64 ZIP | 18,576,553 | `fb4558f45bbd84104076cb1d393379e6a5735e32cf880ad0b1bb25982a7932f3` |
| Per-user setup | 18,040,431 | `3b450e0bf3a44032d95dfa4bb6576206b9b88589433e458fca7c4b653c8341cc` |

GitHub Pages serves [the site](https://dandusnehith.github.io/DE-ENGINE/)
from `main:/docs` with HTTPS. Checked all four gallery views in Chrome, the
guide, manual, repository and release links. Regenerated both local examples
under `DOT_ENGINE_RELEASE/Examples/v0.1.0/Platformer` and verified each replay.

The current scope is one main scene, Windows x64 exports, CPU-composited
2D artwork, horizontal sprite sheets and source-level custom nodes. A full
animation studio, advanced rendering, runtime extension loading and clean
Windows machine validation remain open.

## 0.2.0 — game templates, presentation layer, Lua drawing and audio
New native APIs exposed to Lua: Draw.box/oval/image/text/strip,
Input.is_pressed/tapped, Game.sound/mute/exists. A presentation pass
renders commands after the tick with antialiasing, tinted sprites
and system fonts. Three original games added as editable templates:

* **Mosslight Post** — 18 grid routes, undo stack, hints, parity solver.
* **Vesper Run** — three time-trial courses, perspective road, energy boost.
* **Orbit Warden** — nine waves, three bosses, assisted aim, upgrade screen.

Hub gallery shows covers, genres and summaries. Template projects include
README, TEMPLATE-LICENSE and fully commented Game.lua. All artwork and
music generated by tools/showcase_art.py. Fresh Release build passed
9/9 tests. The 89-file ZIP (22.8 MB) and 22.1 MB installer were verified
against the extracted archive, Hub launch, Editor launch, both scripting
modes, exported game replays, and installer install/repair/uninstall cycle.

## 0.3.0 expansion: twenty more templates and the editor workshop
Engine version moved to 0.3.0; project manifests accept engine "0.3" and
new projects are written with engine "0.3". Thirty editor workflows were
implemented in a single Workshop menu: copy/paste objects, align, distribute,
numbered rename, lock/unlock, selection by tag, sprite, component and
inversion, front/back layer, mirror, quarter turn, snap to grid, apply
appearance, duplicate grid, reset appearance, frame selection, safe-area
guides, scene rulers, PNG capture, validation, asset usage, project
statistics, asset grid mode, scene snapshots, quarter-speed slow motion,
shared gameplay value inspection, mute preview, input recording, and focus mode. Input recording
captures per-step key sets and clicks; stopping writes
Builds/Recorded input.json. The Hub
template dialog became searchable with genre, search and favorite filters
and now lists the full template catalog. Canvas gained safe-area guides,
scene rulers and frame selection. Engine support for preview mute and
isolated Play sessions was added, and preview audio no longer changes game
settings. The 20 new templates (Prism Break, Copper Rally, Orchard Coil,
Driftwell, Moon Lander, Signal Steps, Tidekeeper, Ember Watch, Switchyard,
Paper Trail, Constellation, Pair Garden, Lantern Leap, Meteor Loom,
Pocket Billiards, Clockwork Pinball, Harbor Stack, Chalk Courier, Glassworks
and Foundry Shift) are generated by tools/workshop.py with original
geometric covers and shared studio audio. Each template is a playable
learning-sized Lua project with menus, pause, restart, audio and save
slot 1. A per-template CTest opens every project, compiles its Lua chunk,
simulates five ticks and renders the scene. Fresh Release build passed
9 original tests plus 23 template tests (9/9 CTest, 23/23 template).
Packaging no longer replays the platformer sample under other game
directories; template projects ship under Templates. Steamworks integration
and clean-machine validation remain open.
