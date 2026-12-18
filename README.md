# GTA4Collectibles

Shows the collectibles you still have to get on the map and minimap of **GTA IV: The Complete Edition**.
A marker disappears once its collectible is done.

| Game | Markers |
| --- | --- |
| GTA IV | 200 pigeons, 50 stunt jumps |
| The Lost and Damned | 50 seagulls, 50 stunt jumps |
| The Ballad of Gay Tony | 50 seagulls, 50 stunt jumps |

- **F10** shows or hides the pigeons or seagulls.
- **F9** shows or hides the stunt jumps.

The 15 base jumps of The Ballad of Gay Tony are not added: the game has its own icons for them.

## Install

Made for game version 1.2.0.59. On a version it does not recognise, the plugin stays off.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix) already includes it.
2. Copy `GTA4Collectibles.asi` and `GTA4Collectibles.ini` into the `plugins` folder next to `GTAIV.exe`.

The keys, icons, colours and sizes can be changed in `GTA4Collectibles.ini`.
If something does not work, look at `GTA4Collectibles.log` in the same folder.

## How it works

- What is left comes from the running game, so it always follows the loaded save.
- Markers are kept out of save files. The game saves at most 150 blips, so saving these could push out its own.
- The markers are off in multiplayer.

## Build

Run `build.bat`. It needs Visual Studio 2022, or its Build Tools, with C++.

## Credits

Game structures and code patterns: [IV-SDK](https://github.com/Zolika1351/iv-sdk) and
[FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix).

## License

[GPL-3.0](LICENSE)
