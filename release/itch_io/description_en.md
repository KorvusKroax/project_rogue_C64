Go down through the Dungeons of Doom, find the Amulet of Yendor on level 26 or deeper, and bring it back up to the surface – on a Commodore 64.

This is a rewrite of *Rogue: Exploring the Dungeons of Doom* 5.4.4, the classic that gave the roguelike genre its name. The rules, the monsters, the items and the messages are those of the original; the screen, the keyboard, the options and the disk handling are adapted to the C64.

## Features

- The whole game of Rogue 5.4.4: all 26 monsters, all potions, scrolls, rings, wands and staffs, weapons and armour, traps, dark rooms and mazes, the Amulet of Yendor and the way back up.
- The 80-column dungeon in a 40-column view that follows you, and can be scrolled with the cursor keys.
- A title screen, in-game help, and options that can be saved to disk.
- Saving and restoring on disk; devices 8–11, and saved games on a second drive if you like.
- Fixes for a number of bugs of the original.

## How to play

You need a Commodore 64 (PAL or NTSC) with a 1541, 1571 or 1581 drive, or an emulator such as VICE. Attach `rogue.d64` (or write it to a disk), then type:

```
LOAD"ROGUE",8,1
RUN
```

Loading takes about 1 minute 50 seconds on a 1541 (about 1 minute 30 seconds on a 1581); in an emulator, warp mode makes it much shorter. Keep the disk in the drive while you play: the game loads the title screen again after every game.

The commands are those of the original: `h` `j` `k` `l` `y` `u` `b` `n` to move, `?` for the list of all commands. The user manual is in the download (`manual.txt`).

**In the download:** `rogue.d64` (the game), `manual.txt` (the user manual), `LICENSE.txt`.

**Not in this version:** colours, sound, joystick and cursor-key movement, a top ten list, a fast loader.

## Testing

This version has only been tested in the VICE emulator, mainly on PAL, with 1541, 1571 and 1581 drive emulation. It has not been tried on a real C64, or with JiffyDOS, fast-loader cartridges or SD2IEC. Reports from real hardware are very welcome.

## Credits and license

*Rogue* was created by Michael Toy, Ken Arnold and Glenn Wichman. This C64 version was designed and directed by Károly Balázs; the code was written with the help of Claude (Anthropic's AI), under his direction and review. The game is written in C with the Oscar64 compiler and packed with Exomizer. The logo was made by Claude, and the cover illustration with Google Gemini; Claude put the final cover together from the two, as he directed. This is an unofficial rewrite, not affiliated with or endorsed by the original authors.

Distributed under the BSD-style license of Rogue 5.4.4; the new code is under the same terms.

Source code, the full manual and bug reports: https://github.com/KorvusKroax/project_rogue_C64
