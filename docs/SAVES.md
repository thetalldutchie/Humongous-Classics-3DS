# Save, close and continue

Most supported adventures have their own save screens. Humongous Classics uses the [ScummVM HE engine](https://github.com/scummvm/scummvm/blob/v2026.2.0/engines/scumm/saveload.cpp) and lets each game manage its slots. No emulator state or forced autosave is involved.

1. Wait until you can interact with the scene. Press **START → Save**. Some games block saving during the intro, dialogue and scene changes.
2. Select an empty slot in the game. If the game asks for a name, press **SELECT**, type a short name and tap **Enter** followed by **Done**. If it only shows pictures, choose a slot and wait for the thumbnail.
3. Return to the game. Press **START → Load** to check the slot. Save before returning to **Collection** or closing the app.
4. To continue later, open the same game and edition, wait until the game accepts input, and choose **START → Load** or the game's own load button.

<img src="screens/keyboard.png" alt="The 3DS touch keyboard under a Dutch Pajama Sam save screen" width="360"> <img src="screens/restore.png" alt="The saved game named sam in the original restore menu" width="360">

## Where to look

| Windows edition tested | What to do |
| --- | --- |
| Pajama Sam 1 and 2, Freddi Fish 2–4, Putt-Putt Travels Through Time | The launcher forwards **S** for save and **L** for load. |
| Dutch SPY Fox 1 and Dutch Putt-Putt Saves the Zoo | The app sends **B** for *Bewaren* and **R** for *Roep op*. These are keyboard letters. The physical B button is still right-click. |
| Pajama Sam 3 | Move to the bottom edge to reveal the bar. Tap the little screen on the left. Choose the left cloud button to save or the middle one to load. |
| Freddi Fish 5 | Tap the small lower-left screen and choose Save or Load. |
| Putt-Putt Joins the Circus and Putt-Putt Enters the Race | Tap **Menu** at the bottom left of the dashboard, then choose the save or load tab. |

The last three rows use a visual guide. Press **A** to return and tap the indicated part of the game. This keeps control of the save slot in your hands. If a button is hidden, move the pointer to the bottom of the scene first.

For other editions the launcher's default shortcuts may not match the game. Try its original menu or use **SELECT** to send a key. Arcade titles and activity packs may only store options, scores or profiles. A game with no save feature will not gain one.

## Keep your progress

- Back up **`SD:/3ds/hecollection/`** and keep your original game folders before changing an installation. The app writes save files under `saves/` and keeps the game-to-folder mapping and settings in `collection.ini`. Keep both together.
- Leave existing game directories and filenames in place. If you have two languages of a game, put each in a separate directory. Replacing an old folder with a differently named builder output can make a previous slot seem missing.
- If a slot is missing, verify the edition and original path first. Check that the SD card is writable and has free space. Avoid overwriting any old slot while troubleshooting.
- This app does not import a separate ScummVM installation's saves automatically. The builder never reads or modifies the console's saves.

[Back to the project](../README.md) · [Compatibility](COMPATIBILITY.md)
