# Rogue for the Commodore 64 – User manual

This is a rewrite of *Rogue: Exploring the Dungeons of Doom*, version 5.4.4, for the Commodore 64. The rules, the monsters, the items and the messages are those of the original; the screen, the keyboard, the options and the disk handling are adapted to the C64. A list of the differences is at the end of this manual.

Your goal is the same as in the original: go down through the Dungeons of Doom, find the Amulet of Yendor (it lies on level 26 or deeper), and bring it back up to the surface.

The game runs on a Commodore 64 or 64C, PAL or NTSC, with a 1541, 1571 or 1581 disk drive (or a compatible one) as device 8, 9, 10 or 11. It has only been tested in the VICE emulator, not on real hardware.

## Starting the game

The disk holds four files: `rogue` (the game with its texts), and `title`, `death` and `victory` (the title screen, the tombstone and the victory screen). The game loads the other three itself, so **leave the game disk in the drive** while you play: the title screen is loaded again at the end of every game.

Load and start the game:

```
LOAD"ROGUE",8,1
RUN
```

Use your drive's device number instead of 8 if it is 9, 10 or 11. The game loads its other files from the same drive.

Loading takes a while on a stock drive: first the program itself, then it unpacks itself (about 7 seconds), then the title screen is loaded. While it unpacks and loads the title screen, `loading...` is shown at the bottom of the screen.

| drive | until the title screen appears |
|---|---|
| 1541 or 1571 | about 1 minute 45 seconds |
| 1581 | about 1 minute 25 seconds |

If the title screen cannot be loaded, the game asks you to `insert the game disk and press space`.

There is no way back to BASIC: to leave the game, reset or switch off the computer. If you use a 1581, wait a few seconds after the game has written to the disk (a saved game, the options) before you remove the disk or switch off: the 1581 finishes writing a moment after the game has gone on.

## The title screen

| key | |
|---|---|
| `N` | new game: the game asks for your name (up to 15 characters; the name you used last is offered, RETURN keeps it, ESC goes back) |
| `R` | restore a saved game (see [Saving and restoring](#saving-and-restoring)) |
| `O` | options (see [Options](#options)) |
| `?` | help: the list of all commands (space for the next page, ESC to leave) |

## The screen

The dungeon level is 80 columns wide, but the C64 screen has 40, so you see a window of the level that follows you as you walk. You can also look around without moving:

| key | |
|---|---|
| CRSR ⇔ | scroll the view 8 columns to the right |
| SHIFT + CRSR ⇔ | scroll the view 8 columns to the left |
| CLR/HOME | centre the view on you again |

Scrolling takes no time in the game. After your next step the view follows you again.

The messages appear at the top of the screen, on up to two lines. When a message does not fit, `--More--` appears: press space to read on. `CTRL-P` shows the last message again.

The bottom two lines show your status, for example:

```
Level:3    Gold:25    Hp:14(20)   Hungry
Str:16(16) Arm:5      Exp:2/38
```

`Level` is the dungeon level, `Hp` your hit points (and their maximum), `Str` your strength (and its maximum), `Arm` your armour class (higher is better), `Exp` your experience level and points. When you are hungry, `Hungry`, `Weak` or `Faint` appears at the end of the first line.

When you go down or up a staircase, or fall through a trap door, the screen is cleared and `descending...` or `ascending...` is shown at the bottom while the new level is made (up to about 4 seconds).

## Keys

The commands are the same characters as in the original. On the C64 keyboard:

| key in this manual | on the C64 |
|---|---|
| `a`–`z` | the letter key |
| `A`–`Z` | SHIFT (or SHIFT LOCK) + the letter key |
| `CTRL-a`–`CTRL-z` | CTRL + the letter key, or C= + the letter key |
| `>` `<` `?` | SHIFT + `.` `,` `/` |
| `)` | SHIFT + `9` |
| `[` `]` | SHIFT + `:` `;` |
| `^` | `↑` |
| ESC | RUN/STOP or `←` |
| delete (when typing a name) | INST/DEL |

A held key repeats while the game waits for a command. Keys you press while the game is busy are kept (up to 8) and carried out in order.

### Commands

**Moving.** `h` left, `j` down, `k` up, `l` right, `y` up and left, `u` up and right, `b` down and left, `n` down and right. With SHIFT (`H`, `J`, …) you run in that direction; with CTRL (`CTRL-h`, …) you run until something interesting is next to you.

| key | |
|---|---|
| `f` + direction | fight till death or near death |
| `F` + direction | fight till either of you dies |
| `t` + direction | throw something |
| `m` + direction | move onto something without picking it up |
| `z` + direction | zap a wand or staff in a direction |
| `^` + direction | identify the type of a trap next to you |
| `s` | search for traps and secret doors |
| `>` | go down a staircase |
| `<` | go up a staircase (only with the Amulet) |
| `.` | rest for a turn |
| `,` | pick something up |
| `i` | inventory |
| `q` | quaff a potion |
| `r` | read a scroll |
| `e` | eat food |
| `w` | wield a weapon |
| `W` | wear armour |
| `T` | take armour off |
| `P` | put on a ring |
| `R` | remove a ring |
| `d` | drop something |
| `c` | call (name) an object |
| `a` | repeat the last command |
| `)` | show your current weapon |
| `]` | show your current armour |
| `=` | show your current rings |
| `D` | recall what you have discovered |
| `o` | options (see [Options](#options)) |
| `CTRL-p` | repeat the last message |
| ESC | cancel a command |
| `?` | help |
| `/` | identify a symbol on the screen |
| `S` | save the game |
| `Q` | quit |

**Counts.** Type a number (up to 255) before a command to repeat it, for example `20s` searches twenty times. A count works with `.`, `a`, `s`, `t`, `q`, `r`, `z`, `m` and the moving keys; anything that happens to you (a monster, a trap, hunger) stops it.

**Choosing an item.** When a command asks for an item (`which object do you want to …? (* for list)`), type its letter, or `*` to see the items that fit, or ESC to cancel.

**Not available.** The original's `!` (shell), `CTRL-R` (redraw), `I` (show one item), `v` (version) and `@` (show status) do not exist: the status lines are always visible, and the inventory shows every item.

## Options

Press `O` on the title screen, or `o` during the game. The options are listed one per line; the current line is highlighted.

| option | default | |
|---|---|---|
| Jump to end of run | False | while running, show only where you stop, not every step |
| Follow corridors | False | when running in a corridor, follow its turns |
| Inventory style | Clear | Clear: the inventory on its own screen; Overwrite: over the map, in the top right corner; Slow: one item at a time in the message lines |
| Name | rogue | your name, up to 15 characters |
| Fruit | slime-mold | the name of your favourite fruit, up to 15 characters |
| Save file | rogue.sav | the name of the save file, up to 16 characters |
| Disk device | the drive the game was loaded from | the drive for saved games, 8 to 11 |

On a True/False line press `t` or `f`; on the Inventory style line `o`, `s` or `c`. On the other lines type the new value (the first key clears the old one; RETURN on its own keeps it). RETURN goes to the next line, `-` goes back one line (on a line you type into, only as the first key). RETURN on the last line or ESC on any line leaves the menu at once; the changes you made stay in effect.

**On the title screen** (the menu line says `O - Options (can be saved to disk)`), when you leave the menu with RETURN on the last line, the game asks `save options to disk?` below the options: with `y` the options and your name are written to the file `rogue.cfg`, which the game reads every time it starts; with `n` or ESC nothing is written. If you leave the menu with ESC, the game does not ask, and nothing is written. This file always goes to the game disk (the drive the game was loaded from), not to the drive set in Disk device.

**During the game** `o` shows the same menu (the help calls it `set options (not saved to disk)`), and takes no time in the game. When you leave the menu, the game screen comes back, and the new settings apply at once (for example, the next inventory is shown in the new Inventory style). Options changed during the game are not written to `rogue.cfg`, and a saved game does not keep them either (see [Saving and restoring](#saving-and-restoring)).

## Saving and restoring

**Saving.** Press `S` during the game. The game asks `save file (rogue.sav)?`: `y` saves under that name, `n` lets you type another one. If the file already exists, the game asks whether to overwrite it. After saving, the game ends and the title screen appears. A file name can have up to 16 characters, but not `:` `,` `*` `?` `=` `@`.

**Restoring.** Press `R` on the title screen and answer the same question. The game continues where you saved it. **The save file is deleted from the disk when you restore it**, as in the original: a saved game can be continued only once. Of the options, a saved game keeps only your name and the fruit: these come back with the game, and the other options stay as they are (read from `rogue.cfg`, or set on the title screen).

Saved games go to the drive set in the Disk device option. To keep them on a separate disk, put that disk into another drive and set Disk device to that drive's number.

On a 1541 saving takes about 10 seconds, restoring about 8 seconds, up to about 11 seconds when there is much on the level and in the pack (on a 1581 saving takes about 6 seconds, restoring up to about 9). The drive deletes the save file while you already see the level, so if you press a key at once, your first command may wait a few more seconds. If the disk reports an error, the game shows it (for example `disk error: 62, FILE NOT FOUND`); after a failed save the game goes on. If the save file cannot be deleted after restoring (for example because the disk is write-protected), the game tells you after your first key press, and the restored game ends: press space for the title screen.

## The end of the game

The game ends when you die, when you quit (`Q`, then `y`), or when you come back to the surface with the Amulet.

- When you die, `You die...` appears after the messages of that turn; press space. You lose a tenth of your gold, and your tombstone is shown, with the rest of your gold.
- When you quit, the game shows how much gold you have.
- When you win, `You climb out into the daylight...` appears; press space. Your items are sold, and the game lists what each of them was worth and the gold you had.

Then the game loads the title screen from the game disk, with `loading...` at the bottom of the screen (on a 1541 about 5 seconds; after a death about 8 seconds, together with the tombstone), and asks you to press space. Press space for the title screen.

There is no top ten list: on a stock drive it made the wait after every game about twice as long.

## Differences from the original

The most noticeable differences:

- **Screen:** a 40-column view of the 80-column level, which scrolls with you and with the cursor keys; two message lines at the top and two status lines at the bottom; lists, the help and the tombstone are laid out for 40 columns.
- **Captions and messages:** `descending...` or `ascending...` while a new level is made; `You die...` or `You climb out into the daylight...` before the tombstone or the victory screen; `loading...`, `saving...` or `restoring...` while the game uses the disk.
- **Start:** a title screen with a menu instead of command line options; options from a menu (on the title screen too), saved to `rogue.cfg`, instead of the `ROGUEOPTS` environment variable; a new Disk device option; the Inventory style is Clear by default.
- **Disk:** saved games are files on disk, and they keep only your name and the fruit of the options; there is no top ten list.
- **Missing commands:** `!`, `CTRL-R`, `I`, `v` and `@`. There is no `terse`, `seefloor`, `flush` or `tombstone` option: they were meant for slow terminals (the tombstone is always shown).
- **Limits:** level 254 is the deepest; names and the fruit can have up to 15 characters, the names you give to items up to 20; the tombstone shows no year.
- **Fixes:** several bugs of the original have been fixed (for example, monsters no longer get a permanent +4 to hit you, a Wraith's level drain is no longer undone by the next experience point, and some situations that hung the original no longer do).

The complete list of differences (E1–E27) and fixes (J1–J48), with the details, is in the specification, in Hungarian: [0.3 Eltérések és javítások jegyzéke](spec/00_attekintes.md#03-eltérések-és-javítások-jegyzéke).
