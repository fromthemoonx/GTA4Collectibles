# GTA4Collectibles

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

The 15 base jumps of The Ballad of Gay Tony are not added: the game has its own icons for them.

## Install

| Game version | Download |
| --- | --- |
| 1.2.0.59, the one Steam installs today | [Latest release](https://github.com/fromthemoonx/GTA4Collectibles/releases/latest) |
| 1.0.8.0 | [v1.2.0 for 1.0.8.0](https://github.com/fromthemoonx/GTA4Collectibles/releases/tag/v1.2.0-gta-1.0.8.0) |
| 1.0.7.0 | [v1.2.0 for 1.0.7.0](https://github.com/fromthemoonx/GTA4Collectibles/releases/tag/v1.2.0-gta-1.0.7.0) |
| 1.0.4.0 | [v1.2.0 for 1.0.4.0](https://github.com/fromthemoonx/GTA4Collectibles/releases/tag/v1.2.0-gta-1.0.4.0) |

To check yours, right-click `GTAIV.exe` > Properties > Details > File version. On a version it does not recognise, the plugin
stays off.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix) already includes it.
2. Download the zip for your game version and extract it into the folder that has `GTAIV.exe`.
   On 1.2.0.59 you can also copy the two files from [`plugins`](plugins) into the game's `plugins` folder.

To uninstall, delete the `GTA4Collectibles` files from `plugins`.

The keys, icons, colours and sizes can be changed in `GTA4Collectibles.ini`.
That file lists every key and colour number you can use.
If something does not work, look at `GTA4Collectibles.log` in the same folder.

## How it works

- What is left comes from the running game, so it always follows the loaded save.
- Markers are kept out of save files. The game saves at most 150 blips, so saving these could push out its own.
- The markers are off in multiplayer.

## Credits

Game structures and code patterns: [IV-SDK](https://github.com/Zolika1351/iv-sdk) and
[FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix).

## License

[GPL-3.0](LICENSE). The source code is in [`src`](src).
