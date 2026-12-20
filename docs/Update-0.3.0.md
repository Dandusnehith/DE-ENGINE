# 0.3.0 authoring and updater refresh

- Multi-selection Inspector: relative movement, shared layer/opacity and body/collider settings. Apply is one undo step; locked objects are skipped.
- Beacon Dash: a new editable 2D dodge-and-collect template, bringing the Hub catalog to 24 projects.
- Template smoke tests now enter gameplay and simulate movement instead of testing only title screens.
- `DOT ENGINE UPDATER.exe` checks the latest published GitHub release before the Hub starts. Use the offline button to skip a failed check, or launch the Hub with `--skip-update`.

## Safe installation behavior

Updates use the dedicated `DE-ENGINE-Windows-x64-updater.zip` release asset. The updater requires GitHub's SHA-256 asset digest and verifies the extracted file manifest. Source commits alone do not trigger updates.

New builds are installed side-by-side under `%LOCALAPPDATA%\DE ENGINE\Updates\<asset-id>`. The existing installation and projects are not deleted. Keep projects outside application folders. Old builds remain available for manual rollback. The updater checks on each Hub launch; it does not run a background service.

The digest verifies that the download matches the GitHub release; it is not an independent publisher signature. Update publication therefore depends on the security of the GitHub repository and release account.

This refresh adds a new asset under the existing v0.3.0 release without moving the existing tag or deleting its original ZIP. Download the updater ZIP for these changes. It is not a claim of Unity parity.