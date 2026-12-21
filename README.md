# goonedit

This Windows project reads 3D rooms from The Goonies II. Select a room
with the scrollbar and use the arrow keys to follow doors. Navigation
to 2D areas is unfinished. The project expects a 131,088-byte game file.
No game files or extracted graphics are included.

Open `goonedit.bpr` in C++Builder. The project contains the graphics
decoder, palette and tile rendering code in `gooneditor.cpp`.

The [original import](https://github.com/khansen/goonedit/tree/37ad0b8423dc333d832547aa6912f836438b42da)
keeps the project, sources, binary forms and resource file byte for byte.
The Windows project uses Borland C++Builder 3 and the VCL. Adjust the
local toolchain paths in the project file before building. Compiled
programs, IDE backups and external libraries are omitted.

## Portable tests

Use Make, Python 3 and a C++17 compiler on macOS or Linux.

```sh
make test
make sanitize
```

The tests check the project dependencies, binary form headers and event
handlers. They compile selected methods from the project sources with
test substitutes for platform APIs. The sanitizer build runs the same
tests with AddressSanitizer and UndefinedBehaviorSanitizer.

The fixtures construct small synthetic graphics chunks and door tables
in memory. They exercise bank selection, literal and repeated bytes,
VRAM limits, tile and palette placement, pixel output and navigation.
The suite does not open the Windows file dialog or run a game.
