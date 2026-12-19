# Chalk Courier

Plan a circuit through ten stops and minimize the distance.

## Play

Left / Right: choose stop   Space: travel   Z: undo. Q pauses, R restarts, M toggles audio.

Open the `.dotproj` in DE ENGINE 0.3.0 or choose it in Hub → Game templates. Press F5 to play and Ctrl+B to export.

## Make it yours

`Scripts/Game.lua` contains the settings, initial state, tick update, rendering and menus. The game is script-rendered; its individual pieces are editable in Lua, not separate scene objects. Change the rules in `initGame` and `updateGame`, colors in `C`, or visuals in `renderGame`.

Slot 1 saves best score, wins and audio preference in the user's local profile. Art is original geometric illustration; audio shares the studio's Vesper score and cues. No font binaries are distributed.

This is a learning-sized template, not a Steam-certified product. See TEMPLATE-LICENSE.txt for commercial game usage.
