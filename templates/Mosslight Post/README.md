# Mosslight Post

A woodland delivery puzzle. Push parcels onto green stamps across 18 routes.

## Play in the Editor
1. Open DE ENGINE HUB → Game templates → Mosslight Post.
2. Press **F5** to play. Arrows to move, **Z** to undo, **H** for hint.
3. Press **Ctrl+B** to export a standalone Windows build.

## Script highlights
* `Draw.box`, `Draw.oval`, `Draw.image`, `Draw.text`, `Draw.strip`
* `Input.is_pressed`, `Input.tapped`
* `Game.sound`, `Game.mute`, `Game.save`, `Game.load`, `Game.get`, `Game.set`
* State-machine: title → play → won / pause, with undo stack and hints.

## Level format
`routes = { {player, boxes[], stamps[], walls[], solution[]}, ... }`
The solver in `tools/routes.py` guarantees every level is solvable.

## Persistence
* Slot 1 stores: cleared route count, best steps per route, audio mute.

## Assets
All artwork and music generated at build time by `tools/showcase_art.py`.
Fonts are system Segoe UI and Georgia, never bundled.