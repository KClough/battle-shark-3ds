Battle Shark (Taito, 1989) for the New Nintendo 3DS, with stereo 3D from the slider: a work in progress. **No ROM is included**, and these files hold none of the game's code: the 68000s run in an interpreter, built by GitHub from this repository.

You need a New 3DS, New 3DS XL or New 2DS XL with custom firmware. The original 3DS / 2DS has not been tested. For sound you also need `/3ds/dspfirm.cdc` (dumped with DSP1).

Pick one:

- `BattleShark.cia` puts the game on the HOME menu: install it with FBI
- `BattleShark.3dsx` starts from the Homebrew Launcher: copy it to `/3ds/`

Both need your own MAME ROM set as `/3ds/bshark/bsharkj.zip`.

Controls: touch a point on the touch screen and the sight goes there (holding the stylus fires), or the C-Stick / Circle Pad; A/B/L/R/ZL/ZR fire, START coin then start, START + SELECT quits, D-pad up/down 3D depth. More in the [README](https://github.com/KClough/battle-shark-3ds#readme).

What has been tested: the CIA runs great on my New 3DS. That test was of a build from the day before; the only change since is that the SELECT picture-width option is gone (the picture is always pixel-exact), and this build was checked in an emulator. The game has not been played from start to finish.
