# DE ENGINE 0.3.0 · Windows x64

This release adds 20 more editable game templates and 30 editor workflows,
a redesigned Hub template browser, canvas guides and capture, preview mute
and slow-motion inspection, plus project validation and statistics tools.

### Start here

1. Download **DE-ENGINE-Windows-x64-v0.3.0.zip** from Assets. Use **Extract All** and keep the directory intact.
2. Launch `DOT ENGINE HUB.exe`. Choose **Game templates** from the sidebar.
3. Select any template from the searchable library. Save outside the app folder.
4. Press **F5** to play. Each game has its own controls listed in its README.
5. Press **Ctrl+B** to export a standalone game folder. Distribute the whole folder.

For per-user Start Menu shortcuts and `.dotproj` associations, use
`DE-ENGINE-Setup-x64-v0.3.0.exe` instead.

### The template library

The Hub now lists 23 playable templates: the original Sunfall Relay platformer
(Visual Flow and Lua), the Mosslight Post, Vesper Run and Orbit Warden showcase
games, and 20 additional workshop games:

* **Prism Break** — paddle and multi-hit bricks.
* **Copper Rally** — two-paddle rally against a measured opponent.
* **Orchard Coil** — snake and fruit on a grid.
* **Driftwell** — falling shapes, rotation and line clearing.
* **Moon Lander** — inertial thrust and a soft landing on the pad.
* **Signal Steps** — directional rhythm chart.
* **Tidekeeper** — fishing with depth and line tension.
* **Ember Watch** — lane defense with towers and upgrades.
* **Switchyard** — rotate tiles to connect terminals.
* **Paper Trail** — maze navigation with three keys.
* **Constellation** — repeat a growing sequence.
* **Pair Garden** — reveal and match hidden pairs.
* **Lantern Leap** — jumping runner with timed hurdles.
* **Meteor Loom** — orbiting asteroid field and fuel management.
* **Pocket Billiards** — aim, charge and pocket balls.
* **Clockwork Pinball** — launch, bumpers and flippers.
* **Harbor Stack** — drop slabs and keep the overlap.
* **Chalk Courier** — plan a route through ten stops.
* **Glassworks** — sliding numbered tiles.
* **Foundry Shift** — route cargo into matching bins.

Each template is a complete, editable project with original geometric cover
art, shared studio audio, a commented Lua script and README plus
TEMPLATE-LICENSE notes. Templates are opened from the Hub library or
`templates/catalog.json`.

### Thirty editor workflows

Copy/paste objects, align, distribute, numbered rename, lock/unlock,
selection by tag/sprite/component and inversion, bring to front/send to
back, mirror, quarter turn, snap to grid, apply appearance, duplicate grid,
reset appearance, frame selection, safe-area guides, scene rulers, PNG
capture, validation, asset usage, project statistics, asset grid mode,
scene snapshots, quarter-speed slow motion, shared gameplay values,
mute preview, input recording, and focus mode.

### New Lua APIs

The 0.2.0 APIs remain: Draw.box/oval/image/text/strip,
Input.is_pressed/tapped, Game.sound/mute/exists.

### In this build

* Engine version 0.3.0; project manifests accept engine "0.3".
* Searchable Hub template dialog with genre, search and favorite filters.
* Workshop menu with selection tools, appearance tools, view tools,
  diagnostics, snapshots and playback controls.
* Canvas safe-area guides, scene-coordinate rulers and frame selection.
* Preview mute and slow-motion playback controls that do not change game
  settings.
* Per-template CTest: each project opens, compiles its Lua chunk,
  simulates five ticks and renders the scene.
* Packaging no longer mislabels the showcase games as the platformer sample.

### Verification

Fresh Release build, GCC 15.1 x64, C++20, `-O3 -DNDEBUG`. CTest 32/32
passed: project I/O, platformer simulation in both scripting modes,
standalone exports in both modes, workspace UI automation, gameplay saves,
authoring workflows for Flow and Lua, and one load/simulate/render test per
template (23 templates). Steamworks integration and clean-machine
validation remain open.
