# DOT ENGINE dependency notices

DOT ENGINE code and original Sunfall Relay art: Dandusnehith / DS_DEX_DEV Studios. No third-party reference images are shipped. No general license for redistribution of the studio's work is granted by this file.

* Qt 6.12.1 Core, Gui, Widgets, Sql, QSQLite, qwindows and JPEG plugin: dynamically linked; LGPL-3.0, including applicable third-party notices. Qt Test is used only during development. Keep the libraries replaceable. Nothing in this project restricts reverse engineering for debugging modifications to those libraries. Corresponding Qt source: https://download.qt.io/archive/qt/6.12/6.12.1/submodules/ (qtbase), https://code.qt.io/cgit/qt/qtbase.git/tag/?h=v6.12.1 . Qt copyright The Qt Company Ltd and other contributors. Qt licensing: https://doc.qt.io/qt-6/licensing.html .
* SDL 3.2.28: zlib, https://github.com/libsdl-org/SDL/releases/tag/release-3.2.28
* Box2D 2.4.1: MIT, https://github.com/erincatto/box2d/tree/v2.4.1
* Lua 5.4.8: MIT, https://www.lua.org/license.html
* MinGW-w64, winpthreads, GCC 15.1 runtimes: see accompanying notices including the GCC Runtime Library Exception.
* SQLite: public domain, included by Qt. This software is based in part on the work of the Independent JPEG Group. The distribution also includes portions of the FreeType software, copyright The FreeType Project (www.freetype.org). All rights reserved.
* Inno Setup 6.7.3 builds the installer; its compiler is not included. Terms: https://jrsoftware.org/files/is/license.txt

The Windows archive includes license texts and attribution for the linked Qt modules and embedded third-party components in `Licenses/`. Matching unmodified Qt Base sources are available at https://github.com/qt/qtbase/archive/refs/tags/v6.12.1.tar.gz and alongside this release as a separate source archive. The Qt DLLs may be replaced with compatible builds. Use the Qt 6.12.1 MinGW x64 kit and the instructions in BUILD_INSTRUCTIONS.md to rebuild the applications. Keep dependency notices with copies of the software.
