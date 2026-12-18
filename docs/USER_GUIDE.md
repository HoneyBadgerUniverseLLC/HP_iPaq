# TesseraGrid for Windows CE — user guide

This experimental native application is intended for the HP iPAQ h4150 and
similar ARM Pocket PCs running CE 4.x. Hardware qualification is pending.

## Open and explore

1. Use ActiveSync Explore to copy TesseraGrid.exe into My Documents on the
   Pocket PC. It is a normal file; do not use a ROM updater or flash utility.
2. Open File Explorer on the Pocket PC and tap TesseraGrid.exe.
3. Tap RUN to animate the seeded pattern, STOP to pause or STEP to advance
   exactly one generation. The grid shows generation and population.
4. Draw or erase by tapping or dragging the stylus across the grid.
5. RULE switches among the five supported modes; SEED cycles the built-in
   catalog, RAND creates a random grid, CLR clears, RATE changes the interval.
6. MORE reveals UNDO, SAVE, LOAD, WRAP, EDIT and BACK. SAVE and LOAD are
   temporary in-memory slots, not files. RLE and SNAP are marked N/A.
7. Use the navigation pad for cursor movement and Enter to edit where the
   device generates those standard keys. EXIT closes the app.

Switching away pauses simulation. The display scales to the available work
area to leave Windows CE controls reachable. No user data is written by the
application. Removing the copied executable removes the application.
