<div align="center">

<img src="docs/brand/wordmark.svg" width="760" alt="Humongous Classics for Nintendo 3DS">

**Your childhood PC adventures, one HOME Menu icon.**

[Download v1.2.1](https://github.com/thetalldutchie/Humongous-Classics-3DS/releases/tag/v1.2.1) · [Install](#installation) · [Build your library](builder/README.md) · [All 56 entries](docs/COMPATIBILITY.md) · [Save guide](docs/SAVES.md)

</div>

> **Bring your own games.** This unofficial Nintendo 3DS homebrew app includes a launcher and the ScummVM engine. No commercial games, disc images or installers are included. One supported Windows copy is enough to get started.

I wanted to play the Dutch versions of Pajama Sam, Freddi Fish, SPY Fox and Putt-Putt on my 3DS. I also wanted to pick a game with the D-pad and start playing straight from the HOME Menu. That's how this collection started.

**Choose a series, choose a game, press A.** The app finds your games on the SD card, groups them by series and opens the selected adventure directly. You can return to the collection without relaunching the app.

<p align="center">
<img src="docs/screens/series.png" width="31%" alt="Series carousel with Pajama Sam selected">
<img src="docs/screens/pick.png" width="31%" alt="A Dutch edition of Pajama Sam with a localized description">
<img src="docs/screens/pause.png" width="31%" alt="The custom pause menu below an active game">
</p>

*Captured in Azahar with Dutch Windows copies and the launcher set to English. The public theme uses original graphic symbols for the series. Your copy supplies the game graphics and sound.*

## What's in v1.2.1

- **3D in the collection, 2D in every game.** Raise the slider to add depth to the carousel on a 3D model. The game image stays flat across the entire screen, including the cursor and movies.
- **A single region-free CIA.** No separate engine installation, plugins or per-game CIA builds. The HOME Menu banner is animated and silent.
- **A library that grows with you.** The 56 catalogue entries cover 11 groups. Only detected games and series appear. The menu follows your console language by default. Localized game titles and summaries follow your copy where translations are available.
- **Save in the game.** Open the original save screen or follow the on-screen directions. The touch keyboard lets you name a slot. Dutch SPY Fox 1 and Putt-Putt Saves the Zoo now use the correct shortcuts.
- **Offline SD card builder.** Import multiple supported ISO images, one compilation disc, game folders or a mix. Select what to keep and copy the result to your card. No server, account or upload.

## Installation

1. Use a homebrew-enabled Nintendo 3DS or 2DS system that can install CIAs. If updating, back up `SD:/3ds/hecollection/` and your game folders first. The title ID is `000400000F5C4700`.
2. Download [Humongous-Classics-v1.2.1.cia](https://github.com/thetalldutchie/Humongous-Classics-3DS/releases/download/v1.2.1/Humongous-Classics-v1.2.1.cia) under **Releases → Assets**. Copy it to `SD:/cias/` and install it with **FBI → SD → cias → Humongous-Classics-v1.2.1.cia → Install CIA**. Install an update over the previous version.
3. Add your own game files using either method below. Existing installations can keep their folders.
4. Open **Humongous Classics** from the HOME Menu. Select a series with **A**, pick a game, then press **A** to play. Press **X** to scan again.

### I have one or more discs

[Download the offline builder](https://github.com/thetalldutchie/Humongous-Classics-3DS/releases/download/v1.2.1/Humongous-Builder-v1.2.1.zip), extract it and open **Humongous-Builder.html** on your computer. Add your images or folders, select the titles and choose **Build SD card ZIP**. Extract all parts and merge `ScummGames` into the root of your SD card. Give each edition its own folder.

The builder reads standard ISO 9660 and Joliet images with accessible Windows game files. If your disc contains setup programs, use the installed folder or see the [installer guide](builder/README.md#installer-only-discs). The 3DS does not read ISO files or ZIPs directly.

### I already have my game files

Copy the complete folder for each game, keeping filenames and companion media intact. Directory labels below are examples.

```text
SD:/
  ScummGames/
    Pajama Sam/
      [your original game files]
    Freddi Fish/
      [your original game files]
  3ds/
    hecollection/
      collection.ini    (created by the app)
      saves/            (created by the app)
```

The launcher also scans `SD:/3ds/hecollection/games/` and `SD:/Humongous/Games/`, including subfolders. One copy in one location is enough. An exclamation mark can mean an index was found without its matching data. Check [ScummVM's game file guide](https://docs.scummvm.org/en/latest/use_scummvm/game_files.html) if a title is missing.

## Playing on two screens

The game uses the top screen by default. Move the pointer on the touch screen or with the Circle Pad. Under **Settings → Screen**, choose **Top**, **Bottom** or **Both**.

| Control | Collection | During a game |
| --- | --- | --- |
| Left / right | Browse the carousel | Use the Circle Pad to move the pointer |
| A / B | Select / back | Left / right click |
| X / Y | Scan / settings | Skip a line or scene when supported |
| L / R | Browse or change settings page | Magnifier when available on both screens / switch stylus mode |
| START | Settings | Pause, save, load, settings or return to the collection |
| SELECT | — | Open the touch keyboard |

<p align="center">
<img src="docs/screens/prefs.png" width="31%" alt="Screen and 3D preferences">
<img src="docs/screens/keyboard.png" width="31%" alt="Giving a save slot a name with the touch keyboard">
<img src="docs/screens/restore.png" width="31%" alt="A named game slot after restarting the application">
</p>

**Save before leaving a game.** Choose **START → Save**, select an empty slot and, when asked for a name, press **SELECT**, type, then tap **Enter → Done**. Some games use a button on their dashboard. [See the per-game instructions](docs/SAVES.md).

**No sound?** Check the volume and audio settings. The 3DS backend uses `SD:/3ds/dspfirm.cdc` for game audio. If it is missing, see [ScummVM on 3DS](https://docs.scummvm.org/en/latest/other_platforms/nintendo_3ds.html) and the [Rosalina DSP setup guide](https://3ds.hacks.guide/finalizing-setup.html#section-iii-rtc-and-dsp-setup).

## Games and compatibility

<p align="center">
<img src="docs/screens/sam.png" width="48%" alt="Pajama Sam in the bedroom">
<img src="docs/screens/spy-loaded.png" width="48%" alt="Spy Fox in the town after loading a save">
<img src="docs/screens/fish.png" width="48%" alt="Freddi Fish and Luther underwater">
<img src="docs/screens/car.png" width="48%" alt="Putt-Putt outside the shop">
</p>

**16 Dutch Windows editions** reached their introduction or gameplay, opened the pause screen and returned to the library during testing of the 1.2 series. The other 40 catalogue entries include games, activities and an interactive catalogue. These have not received the same tests. See [all titles and save results](docs/COMPATIBILITY.md).

The final public CIA reached the same menu in Azahar with its region override disabled for Japan, the Americas, Europe, Australia, China, Korea and Taiwan. Physical consoles and individual game editions may differ. [Testing notes](docs/TESTING.md) explain exactly what was checked.

## What I learned

The first version gave the entire game image a tilt in 3D. A painted room and a moving character share one flat image, so that approach tilted their outlines together. On the handheld it looked distracting. The collection has its own separate cards and background, so the slider can place those at different depths while leaving the original adventures alone.

Saving taught me a similar lesson. Two translations of a game can expect different keyboard letters. The launcher checks the detected edition and lets the game handle its own slot format. That is also why a minigame without a save menu does not suddenly gain one.

## Contributing and credits

Have a different release or translation? [Open an issue](https://github.com/thetalldutchie/Humongous-Classics-3DS/issues) with your game title, edition, language, console model, app version and steps to reproduce. Tell us whether the game appears, starts, saves and reloads. **Do not attach game files, installers, firmware or disc images.**

I directed the project and tested it on my handheld. AI wrote the launcher and integration code with my feedback. Earlier builds were tried on hardware. The release checks above are emulator results.

- The [ScummVM team](https://www.scummvm.org/) and [contributors](licenses/AUTHORS) made the engine, game detection and Nintendo 3DS backend possible.
- Thanks to [devkitPro](https://devkitpro.org/), [Project_CTR](https://github.com/3DSGuy/Project_CTR), [bannertool](https://github.com/Steveice10/bannertool), [pycgfx](https://github.com/skyfloogle/pycgfx) and [Azahar](https://azahar-emu.org/).
- [Build instructions](docs/BUILD.md) · [Changelog](CHANGELOG.md) · [GPL license](LICENSE) · [Third-party notices](licenses/COPYRIGHT)

An unofficial fan project. No affiliation with Nintendo, Humongous Entertainment, their rights holders or the ScummVM project. Game names, graphics shown in gameplay screenshots and trademarks belong to their respective owners.
