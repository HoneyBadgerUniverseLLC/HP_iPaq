# TesseraGrid for Windows CE — technical guide

## Architecture

The portable MIT-licensed C engine and RGB565 appliance renderer are shared
from the previous experimental project. The CE platform layer uses standard
Unicode Win32 CE window messages, a 25 ms timer, GetTickCount, stylus mouse
events and GDI. It preserves the 240 x 320 logical coordinate system, fits
the client area with aspect ratio preserved, and converts RGB565 to a
bottom-up 24-bit BGR DIB for StretchDIBits. The program exits via an explicit
button or Escape. It holds simulation state only in RAM.

The target is ARMv4 ARM state, CE 4.00 subsystem, static compiler support,
COREDLL import only. No kernel API, physical memory mapping, ROM access,
registry modification or raw storage is used. OS APIs and GDI behavior must
still be checked on actual CE 4.20 hardware.

## Build and validation

CeGCC arm-mingw32ce 0.59.1 (GCC 4.4.0) from the official SourceForge release.
The original archive SHA-256 is
dd7e08204330323fb392b83aeb16abdf9d165eeebd9bcb93dc7f9560b8027470.
The historic Linux compiler is a 32-bit host executable; keep old host
libraries isolated rather than replacing system libraries.

Run make test, make all and make inspect. Host tests cover the rule engine,
catalog, CRC snapshot rejection, input, timing, bounds, viewport and RGB565
conversion. The binary must be PE32 ARMv4, CE subsystem 9 version 4.00, with
only COREDLL imports. That is a build/ABI check, not physical qualification.

Physical checks: launch, paint orientation/color, every stylus button, drag,
navigation, pause/resume, all rules, timer, exit and repeated launch.
File import/export and persistent save are future CE application work.
