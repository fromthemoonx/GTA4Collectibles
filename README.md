# GTA4Collectibles

Tired of alt-tabbing 500 times or looking at youtube guides for the gta4 collectibles? Well say no more

Shows the collectibles you still have to get on the map and minimap of **GTA IV: The Complete Edition**.
A marker disappears once its collectible is done.

![Pigeons and stunt jumps marked on the pause menu map](images/map.webp)

![A pigeon marked on the minimap while driving](images/minimap.webp)

| Game | Markers |
| --- | --- |
| GTA IV | 200 pigeons, 50 stunt jumps |
| The Lost and Damned | 50 seagulls, 50 stunt jumps |
| The Ballad of Gay Tony | 50 seagulls, 50 stunt jumps |

- **F10** shows or hides the pigeons or seagulls.
- **F9** shows or hides the stunt jumps.

The 15 parachute base jumps of The Ballad of Gay Tony are not marked: the game has its own icons for them.

## Install

Works on game versions **1.2.0.59** (the one Steam installs today), **1.0.8.0** and **1.0.7.0**.
To check yours, right-click `GTAIV.exe` > Properties > Details > File version.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   Skip this if you have [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix), which already includes it.
2. Download the zip from [Releases](https://github.com/fromthemoonx/GTA4Collectibles/releases/latest).
3. Extract it into the folder that has `GTAIV.exe`.

To update, extract the new zip over the old files. Keep your own `GTA4Collectibles.ini` if you changed it.
To uninstall, delete the `GTA4Collectibles` files from the game's `plugins` folder.

## Settings

Open `GTA4Collectibles.ini` in the `plugins` folder to change the keys, icons, colours and sizes.
It lists every key and colour number you can use. Changes apply the next time the game starts.

## If it does not work

Look at `GTA4Collectibles.log` in the `plugins` folder. On a game version it does not recognise, the plugin stays off.

## How it works

- The plugin asks the running game what is left, so the markers always match the loaded save.
- Markers are kept out of save files. The game saves at most 150 blips, so saving these could push out its own.
- The markers are off in multiplayer.

## Credits

Game structures and code patterns: [IV-SDK](https://github.com/Zolika1351/iv-sdk) and
[FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix).

## License

[GPL-3.0](LICENSE). The source code is in [`src`](src).
