# Mina the Hollower Ultrawide Fix

![Mina the Hollower at 3440x1440 with the fix](images/screenshot.png)

A fix that makes Mina the Hollower use the full width of an ultrawide screen without stretching anything. You just see more of the world to the sides (Hor+), and the pixels stay square.

**New in 1.1:** 16:10 support. Screens taller than 16:9, like the Steam Deck, get the same treatment: you see more of the room above and below (Vert+) instead of black bars.

Tried my best to keep it looking like something the devs could have shipped instead of being bolted on.

## What it does

- Gameplay fills the whole width of a 21:9 screen, at the game's own integer pixel scale. 32:9 seems to work as well and was tested a little bit but should be considered somewhat experimental. 
- Rooms that are narrower than your screen open up only to their own width, so you never see past the edge of a room. The rest stays black. 
- Cutscenes stay 16:9 with black bars on the sides, the way they were made.
- The HUD stays in the middle 16:9 area by default, and the black HUD bar along the bottom runs the full width of the screen.
- Menus, the pause screen and loading screens look the same as they do at 16:9.
- On taller screens (16:10, like the Steam Deck) gameplay fills the full height, the HUD sits at the bottom of the screen, and rooms that are shorter than your screen open up only to their own height.

There's also an optional spanned HUD that pushes the HUD out to the screen edges. It works, but various elements are still 16:9 so there can be some inconsistency from the normal game. Dialogue boxes over HUD elements and the HUD elements not aligning in the pause menu are the two I've caught. If that doesn't bother you, turn it on in the INI.

## Install

1. Download the latest release from the Releases page.
2. Put `version.dll` and `MinaUltrawideFix.ini` next to `MinaTheHollower.exe`.
3. Start the game.

To remove it, delete those two files. No ASI Loader is needed. The fix loads itself.

If something isn't working, check `MinaUltrawideFix.log` in the game folder. It says whether the fix was installed, and if not, why not. If the fix can't find what it needs, it leaves the game alone rather than guessing.

## Settings

Editable in `MinaUltrawideFix.ini`. Each option is explained in within the .ini. The main ones:

| Setting | Default | What it does |
|---|---|---|
| `SpannedHUD` | 0 | 1 spreads the HUD out to the screen edges (see above). |
| `FullWidthHUDBar` | 1 | The black bar under the HUD goes all the way across. |
| `FitRoomWidth` | 1 | Narrow rooms open to their own width. 0 keeps them at 16:9. |
| `CutscenesIn16x9` | 1 | Keeps cutscenes pillarboxed. |
| `WidthOverride` | 0 | Forces a view width in game pixels. 0 picks it from your screen. |
| `TallScreens` | 1 | Fills screens taller than 16:9 (Steam Deck). 0 keeps the original height. |
| `VerticalClip` | 1 | Cuts the view off at a short room's own height. Set to 0 if you get crashes entering rooms. |

## Game versions

I built and tested this on the GOG version. It finds the game code by pattern, not by fixed addresses, so the Steam version should work too and has been tested but less extensively. If it doesn't, the log will say so. Please open an issue with the log attached.

## Steam Deck / Linux

The Steam Deck's screen is 16:10, which is taller than 16:9. As of 1.1 the fix supports 16:10, so the game fills the whole Deck screen instead of showing black bars at the top and bottom.

The game runs through Proton there, so add this to the game's launch options in Steam so the fix gets loaded:

```
WINEDLLOVERRIDES="version=n,b" %command%
```

## Known issues

- A room-to-room scroll can briefly show a gap in the HUD bar.
- At 16:10, cutscenes may not show things as intended. They fill the taller screen too, so you can see a little extra picture above and below that wasn't meant to be in frame.
- Various visual inconsistencies with spanned HUD. Dialogue boxes overlap and the HUD isn't centered to the pause menu as described above. 

## Reporting issues

If something looks wrong, please [open an issue](https://github.com/Errantt/Mina-the-Hollower-Ultrawide-Fix/issues) and attach:

- A screenshot or short video clip showing the problem.
- Your save file, ideally from close to where it happens. Saves are in `%APPDATA%\Yacht Club Games\Mina the Hollower\` (paste that into the File Explorer address bar). Zip up the folder's contents and attach the zip.
- `MinaUltrawideFix.log` and `MinaUltrawideFix.ini` from the game folder.
- Your resolution, and whether you're on Steam or GOG.

## AI disclosure

Claude was used heavily for this project. It did most of the reverse engineering, wrote the assembly, and the loader code. I did the testing on real hardware, made the calls on how things should look and behave, and caught what was broken along the way. 

## Thanks

Thanks to Yacht Club Games for the game.

## License

MIT. See [LICENSE](LICENSE).
