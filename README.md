# TesseraGrid for Windows CE 4

A lightweight native cellular automata application for classic ARM Pocket PCs,
initially targeting the HP iPAQ h4150 with Windows Mobile 2003 (CE 4.20).
This is a normal Windows CE application, not an operating system, ROM or
bootloader. No firmware replacement or SD card is required.

## Features

- Five rules: Life, HighLife, Brian's Brain, Wireworld and Langton's Ant.
- 48 x 48 grid, 12 built-in patterns, random seeds and wrap/fixed boundaries.
- Run, pause, single-step, four speeds, stylus drawing and hardware navigation.
- Undo and one in-memory save/load slot. No network or raw disk access.

The first native ARMv4 executable has been built using CeGCC 0.59.1 with
Windows CE 4.00 subsystem metadata and only the OS COREDLL dependency.
The host engine and display mapping tests pass. **Physical CE execution is
not yet verified.** RLE and snapshot file import/export are not yet exposed
by this version; their portable codecs remain in the engine.

[User guide](docs/USER_GUIDE.md) · [Technical guide](docs/TECHNICAL_GUIDE.md)

## Build

Use the ARM mingw32ce variant of [CeGCC](https://cegcc.sourceforge.net/).
With its compiler and objdump on PATH:

```sh
make test
make all inspect
```

Output: `build/TesseraGrid.exe`. Transfer it using ActiveSync to a normal
folder on an ARM Pocket PC. Launch it from File Explorer. No installer or
additional DLLs are intended. Use EXIT to close; the RAM save is lost.

## License

[MIT](LICENSE) — Honey Badger Universe LLC.
