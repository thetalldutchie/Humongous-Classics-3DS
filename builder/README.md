# Humongous Builder

**Install the CIA once. Prepare one or many games on your computer.** The builder makes a folder for the SD card. The same 3DS app opens every game. It never uploads your discs, runs an installer, or bundles a ROM into the app.

## Start here

1. Download the [builder ZIP](https://github.com/thetalldutchie/Humongous-Classics-3DS/releases/download/v1.2.1/Humongous-Builder-v1.2.1.zip) and extract it. Open **Humongous-Builder.html** in a recent desktop browser. It works offline.
2. Choose **Add ISO files** or drop several ISO files on the window. **Add folder** reads a game folder, a parent folder of games or an extracted disc. You can combine inputs and add more before building.
3. Check each game and uncheck copies you do not need. Identical names get separate folders. The builder identifies likely Windows titles by their filenames. The 3DS checks the actual edition and language.
4. Choose **Build SD card ZIP**. Wait until it finishes and download every part. The builder uses uncompressed ZIPs so allow enough space for both the ZIPs and the extracted files.
5. Extract the downloads locally. Merge the resulting `ScummGames` folders at the root of your SD card. Keep an existing game in its original location. Use a new folder name if you already have another edition of that game.
6. Safely eject the card. Open **Humongous Classics** and press **X**. Only series with detected games appear.

You can also copy a complete, already extracted game into `SD:/ScummGames/<game>/` by hand. Keep each game's original filenames, audio and movies. If a browser cannot handle a large disc, add fewer discs per batch. Very large collections are split between games into independent archives of at most 3,500 MiB apiece.

## Which discs work?

- Uncompressed 2,048-byte-sector ISO 9660 and Joliet images containing accessible Windows game data. One compilation can contain many game directories.
- Common layouts include `.HE0` with `.HE1`, `.(A)` or `.HEA` and older `.000` with `.001`. A matching pair alone does not guarantee a complete installation. Only recognized game-data extensions in the index directory are copied. For an unusual layout, use the complete installed folder instead.
- The builder skips Windows launchers, installers and unrelated documents. It cannot unpack arbitrary installers, BIN/CUE, multi-extent files, encrypted media, or UDF-only images. It does not repair damaged files or recover absent audio.
- Catalogue entries and the importer have different jobs. A game can be playable through the launcher even when its filenames are unfamiliar to the builder. See the [catalogue](../docs/COMPATIBILITY.md) and [ScummVM game files guide](https://docs.scummvm.org/en/latest/use_scummvm/game_files.html).

## Installer-only discs

The easiest option is to select your **installed game folder**. For ordinary Inno Setup packages there is also a local helper. It needs Python 3.9 or later and [innoextract](https://constexpr.org/innoextract/) on the command path. Work on your own discs and keep a backup.

Mount or extract each disc locally, then point the helper at one or more extracted directories or individual setup files. Use a new output directory outside those inputs.

```sh
python3 extract_installers.py "Disc 1" "Disc 2" -o "Staged games"
```

On Windows you can use `py -3` in place of `python3`. Add the entire **Staged games** folder in the browser builder. The helper also recognizes the simple SWASH wrapper used on some compilation discs. It invokes innoextract on a temporary copy and stages selected game data only. It never starts the Windows executable. Check skipped files in the terminal. Support for your particular installer is unverified.

## Build the standalone page from source

From the repository root, run `python3 tools/pack_builder.py`. No web server or JavaScript framework is required. `node tests/builder.cjs` and `python3 tests/installers.py` exercise synthetic files. The optional DOM test `node tests/page.cjs` needs jsdom.
