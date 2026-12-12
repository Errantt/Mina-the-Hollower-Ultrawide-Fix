# Mina the Hollower Ultrawide Fix

A fix that makes Mina the Hollower use the full width of an ultrawide screen without stretching anything. You just see more of the world to the sides (Hor+), and the pixels stay square.

I have a 3440x1440 monitor and the game pillarboxes to 16:9, so I wanted to fix that. I tried to keep it looking like something the devs could have shipped, not something bolted on.

## What it does

- Gameplay fills the whole width of a 21:9 screen, at the game's own integer pixel scale.
- Rooms that are narrower than your screen open up only to their own width, so you never see past the edge of a room. The rest stays black.
- Cutscenes stay 16:9 with black bars on the sides, the way they were made.
- The HUD stays in the middle 16:9 area by default, and the black HUD bar along the bottom runs the full width of the screen.
- Menus, the pause screen and loading screens look the same as they do at 16:9.

There's also an optional spanned HUD that pushes the HUD out to the screen edges. It works, but the dialogue box is still 16:9, so it sits on top of the middle of the HUD and the portrait frame can overlap the item icons. If that doesn't bother you, turn it on in the INI.

## Install

1. Download [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (x64). Rename its DLL to `dxgi.dll` and put it next to `MinaTheHollower.exe`.
2. Download this fix from the Releases page. Put `MinaUltrawideFix.asi` and `MinaUltrawideFix.ini` in the same folder.
3. Start the game.

To remove it, delete those three files.

If something isn't working, check `MinaUltrawideFix.log` in the game folder. It says whether the fix was installed, and if not, why not. If the fix can't find what it needs, it leaves the game alone rather than guessing.

## Settings

Everything lives in `MinaUltrawideFix.ini`, and each option is explained in there. The main ones:

| Setting | Default | What it does |
|---|---|---|
| `SpannedHUD` | 0 | 1 spreads the HUD out to the screen edges (see above). |
| `FullWidthHUDBar` | 1 | The black bar under the HUD goes all the way across. |
| `FitRoomWidth` | 1 | Narrow rooms open to their own width. 0 keeps them at 16:9. |
| `CutscenesIn16x9` | 1 | Keeps cutscenes pillarboxed. |
| `WidthOverride` | 0 | Forces a view width in game pixels. 0 picks it from your screen. |

## Game versions

I built and tested this on the GOG version. It finds the game code by pattern, not by fixed addresses, so the Steam version should work too, but I haven't tested it there yet. If it doesn't, the log will say so. Please open an issue with the log attached.

## Known issues

- A room-to-room scroll can briefly show a gap in the HUD bar.
- The spanned HUD has the dialogue overlap described above.

## Building

The game code changes started out as a Cheat Engine table (`cave/MinaUltrawide.CT`). `build.sh` turns that table into the ASI on Linux with mingw-w64, and there's a short explanation of each step at the top of that file. If a game update breaks the patterns, `tools/genpat.py` can regenerate them from the new exe.

## AI disclosure

I made this with a lot of help from AI (Claude). It did most of the reverse engineering, wrote the assembly and the loader code, and also drafted this README. I did the testing on real hardware, made the calls on how things should look and behave, and caught what was broken along the way. I'm being upfront about it because I think people should know.

## Thanks

Thanks to Yacht Club Games for the game, and to ThirteenAG for Ultimate ASI Loader.

## License

MIT. See [LICENSE](LICENSE).
