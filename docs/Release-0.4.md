# DE ENGINE 0.4.0 — Visual Flow first steps

## Clover Cottage template update
The refreshed 0.4.0 build includes 25 Hub templates. Clover Cottage is a cozy, untimed gardening game: plant, water and harvest six flowers, then deliver a bouquet home. Original garden artwork, editable Lua, pause/restart, and gameplay regression tests are included. In Hub, open Templates and choose the Cozy category. Launch the updater to download the refreshed bundle.

## Updater launcher fix
The updater now opens the installed Hub automatically when checking fails or times out, and records the reason in its session log. It uses the Windows system PowerShell path rather than relying on PATH. A real missing-script failure was tested and successfully opened the installed Hub. Source-only changes and unrelated release attachments do not install anything: publish a new compatible build ZIP to deliver an application update.

## Added
- Three validated, ready-wired behavior recipes: left/right movement, grounded platformer jumping, and tagged collectibles.
- Node browser category filters, multi-word purpose search, descriptions, explicit Add button, and no-results feedback.
- Plain-language guidance in node editing; wired constants are disabled instead of appearing editable.
- Graph validation command and a beginner tutorial at `visual-flow.html`.
- Updater rechecks cached installation manifests and rejects damaged cached files. Offline launch suppresses late update callbacks.

## Update and installation
Extract the complete `DE-ENGINE-Windows-x64-updater.zip` and open `DOT ENGINE HUB.exe`. The updater checks published releases, not source commits. Old updater-enabled 0.3.0 installations discover this release automatically.

Updates remain side-by-side; old installations and project folders are never deleted. Keep projects outside application folders. Use the offline launch button if the network is unavailable. Checksums verify release/download consistency, not an independent publisher signature.

## Scope
The engine stays 2D. Recipes replace the current graph with undo support and do not automatically change scene physics settings. Connection validation is not a proof that gameplay is correct. Test your own projects before distribution.