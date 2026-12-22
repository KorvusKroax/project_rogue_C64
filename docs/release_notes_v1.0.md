# Rogue for the Commodore 64 – v1.0

A rewrite of *Rogue: Exploring the Dungeons of Doom* 5.4.4 for the Commodore 64: the rules, monsters, items and messages of the original, on the C64's screen, keyboard and disk drive.

## Download and start

Download `rogue.d64` below, attach it or write it to a disk, then:

```
LOAD"ROGUE",8,1
RUN
```

Loading takes about 1 minute 50 seconds on a 1541 (about 1 minute 30 seconds on a 1581). Keep the disk in the drive while you play: the game loads the title screen again at the end of every game (about 10 seconds on a 1541, about 13 seconds after a death).

How to play: [user manual](https://github.com/KorvusKroax/project_rogue_C64/blob/v1.0/docs/manual.md).

## What's in it

- The whole game of Rogue 5.4.4: all 26 monsters, all potions, scrolls, rings, wands and staffs, weapons and armour, traps, dark rooms and mazes, the Amulet of Yendor and the way back up.
- A 40-column view that follows you over the 80-column level, and can be scrolled with the cursor keys.
- A title screen with options (saved to disk), help, and saving and restoring on disk; the options can be changed during the game too.
- Devices 8–11, and an option to keep saved games on a second drive.
- Fixes for a number of bugs of the original.

## Not in this version

- Colours, sound, joystick and cursor-key movement.
- A top ten list: on a stock drive it made the wait after every game about twice as long.
- A fast loader: the game uses the standard KERNAL routines, so loading and saving are slow on a stock drive (on a 1541 saving takes about 10 seconds, restoring about 8).

## Testing

This version has only been tested in the VICE emulator (x64sc 3.10), mainly on PAL, with 1541, 1571 and 1581 drive emulation on devices 8 to 11; on NTSC a shorter check covered loading, play, help, saving and a win. It has not been tried on a real C64, or with JiffyDOS, fast-loader cartridges or SD2IEC. The rules are checked by built-in test programs, by a robot player and by a complete game played through from level 26 to the win. Bug reports are welcome in the [issues](https://github.com/KorvusKroax/project_rogue_C64/issues).

## License

Distributed under the BSD-style license of the original Rogue 5.4.4; the new code is under the same terms. See [LICENSE](https://github.com/KorvusKroax/project_rogue_C64/blob/v1.0/LICENSE).
