# Native Windows build

Use Windows 11 x64, Qt 6.12.1 `mingw_64`, MinGW 15.1 x64 and Ninja from
the Qt installer. CMake 4.4.4 tested. No global PATH edits are required.
In PowerShell, from the repository (or `Source\Complete Engine Source`):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1 -Qt C:\Qt
```

The default build directory is `%TEMP%\opencode\dot-build`. CMake downloads
hash-pinned sources for Lua 5.4.8, Box2D 2.4.1 and the SDL 3.2.28 x64 development
package. For offline builds put the matching `dot-lua.tgz`, `dot-box.tgz` and
`dot-sdl.tgz` archives in the parent of the build directory. See CMakeLists.txt.
Use a new `-Build` directory if moving the source. Tests launch interactive
Windows game windows and need OpenGL 3.3 plus an audio endpoint. Run `build.ps1`
again after changes; the application binaries are in `<Build>\bin`.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1 -Compiler "C:\Path To Inno Setup 6\ISCC.exe"
```

Use Inno Setup 6.7.3. Specify the same `-Qt` and `-Build` if overriding either.
The script writes `DOT_ENGINE_RELEASE` beneath the source tree. Use a clean
output location for each distribution, and keep authored projects elsewhere.
Checked-in artwork needs no Python to run; regenerating it uses Python 3.15
and Pillow 13. The build does not install global packages or modify Qt.
