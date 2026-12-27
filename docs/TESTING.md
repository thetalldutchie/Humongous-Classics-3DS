# Release checks

## Version 1.2.1

The public and personal builds use the same launcher and ScummVM source. They differ in artwork and HOME Menu sound. A comparison of the two executable sections found only the three copies of the ScummVM compilation time changed. The in-game tests used personal Dutch Windows copies on isolated emulated SD cards. No game data is part of the downloads.

- **Installer.** Verified title ID `000400000F5C4700`, product code `CTR-P-HHCE`, internal version 1057, both copies of the region field (`0x7FFFFFFF`), executable integrity and the resource list. Compared the installed executable with the content extracted from the CIA.
- **Update.** Installed the personal 1.2.1 over 1.2. The 28 files in the test saves directory had identical checksums immediately before and after the install. This check covers the tested upgrade path only. Back up your SD card before upgrading.
- **Library.** Created a test ISO from 16 extracted game folders, built an SD archive locally and checked all 87 original data files byte for byte. Extracted the archive onto a clean test SD card. The public CIA detected 16 games in four series.
- **Region.** With Azahar's region-free patch off, the public build reached the same collection screen with each of the seven region settings. Japan, the Americas, Europe, China, Korea and Taiwan were tried in New 3DS mode. Australia was tried in original 3DS mode. These settings test startup. They do not prove compatibility with every physical console, model or language pack.
- **Stereo.** With emulated depth at 100%, all five sampled bands in a side-by-side capture of the Pajama Sam bedroom had identical left and right pixels. The collection showed different views before and after gameplay. This single scene is a regression check for the previous full-image tilt.
- **Save paths.** Named a slot in Pajama Sam 1 on the public build, restarted the app under multiple region settings and loaded it from the original screen. Tested the Dutch SPY Fox 1 shortcut through the public pause menu. Used the updated Putt-Putt Saves the Zoo shortcuts to save a second slot and load it on the personal build.
- **Builder.** Synthetic tests cover ISO 9660 and Joliet, invalid extents, duplicate inputs, multi-game discs, ZIP checksums, split archives, cancellation, wrapper parsing and path handling. The real compilation test used accessible game files. The optional installer helper has not been run on every commercial disc.

## Scope of the catalogue

The [catalogue](COMPATIBILITY.md) records the broader 1.2-series tests, including earlier builds. The 16 launch checks cover an introduction or playable scene, pause and return. A save test can involve native keyboard input, an original in-game icon or a launcher shortcut. No complete game playthrough or frame-rate claim is implied. Other editions still need reports.

The 3DS controls its own LCDs and sound hardware. The emulator does not fully emulate the backlight calls. Confirm touch alignment, the physical slider, the HOME Menu banner, audio, sleep and wake on a real device.

[Back to the README](../README.md)
