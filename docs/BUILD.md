# Build the app from source

You do not need a compiler to play. [Install the release](../README.md#installation) or open the [offline SD card builder](../builder/README.md).

## Source layout

- `native/collection.cpp` handles discovery, language selection, the two carousels, the pause menu and save shortcuts. `native/catalogue.inc` is the compiled list of titles and translated strings. The adjacent text files contain reference copy.
- `native/carousel.h` contains the wraparound animation. `native/keyboard.inc` feeds keystrokes to the engine. `native/he_memory.inc` selects the memory budget.
- `tools/integrate.py` applies the project changes to a local, pinned [ScummVM 2026.2.0 tree](https://downloads.scummvm.org/frs/scummvm/2026.2.0/). It keeps clean copies of edited upstream files under `deps/upstream-files`. Change the integration script or `native/`, since edits inside the generated dependency tree can be overwritten.
- `tools/package.sh` assembles the HOME Menu icon, animated banner and CIA. `tools/verify.py` checks the final package, including the version, resource allowlist and both copies of the SMDH metadata.
- `assets/theme.tar.gz` contains the public theme at runtime resolution. It does not contain game data. `tools/theme.mm`, `tools/shapes.inc`, `tools/orbit.py` and `tools/rig.py` are its sources.
- `builder/` is independent of the console app. `python3 tools/import_catalog.py deps/scummvm-2026.2.0` refreshes filename aliases. `python3 tools/list_titles.py` updates the documented tests and game list. `python3 tools/pack_builder.py` creates the offline HTML.

## Environment

The release was compiled on an Apple Silicon Mac. A clean checkout needs Bash, Python 3.9+, make, curl, tar with xz support, and a working [devkitPro 3DS toolchain](https://devkitpro.org/wiki/Getting_Started). Install devkitARM, the 3DS rules and startup objects, libctru, citro3d, 3ds-zlib, 3ds-libpng and 3ds-freetype. The ScummVM configure script needs to find FreeType via the portlibs configuration. Also install smdhtool, [bannertool](https://github.com/Steveice10/bannertool) with `makebanner -ci` support and [makerom](https://github.com/3DSGuy/Project_CTR/tree/master/makerom). These external utilities are not bundled.

Set `DEVKITPRO` to the toolchain directory. In a normal development shell run the following from the repository root.

```sh
bash build.sh
```

The script checks the source archive, integrates the 3DS backend changes, compiles the SCUMM and HE engines and produces `dist/Humongous-Classics-v1.2.1.cia` and `Humongous-Builder.html`. No game files or proprietary development kit are required. The exact build timestamp is embedded by ScummVM. SHA-256 values can differ between builds.

The original, unmodified [upstream archive](https://downloads.scummvm.org/frs/scummvm/2026.2.0/scummvm-2026.2.0.tar.xz) can also be placed at `deps/scummvm.tar.xz` for an offline build. Its SHA-256 is `4e10ed977daa36780c97a9b3bd7c124842f5ed9b0bfea4e8e35eda4658fa60f3`. All project-specific changes are in this repository. Use a fresh dependency tree if switching upstream versions.

### Packaging versions

Use a makerom build that correctly encodes the CIA title version. A 0.19.0 checkout used for testing had conflicting version macros. If your installation has that issue, build an isolated copy of Project_CTR, apply `tools/makerom-0.19.patch` from its root and rebuild makerom. The patch isolates the utility's version constants from its title-version fields. Set `MAKEROM` to the absolute path of that copy. The app expects version 1057 (1.2.1) and ID `000400000F5C4700`. Do not release a package that fails the verifier.

## Optional checks and visual assets

```sh
mkdir -p build
c++ -std=c++17 tools/motion-test.cpp -o build/motion && build/motion
c++ -std=c++17 tools/memory-test.cpp -o build/memory && build/memory
node tests/builder.cjs
python3 tests/installers.py
```

The builder tests use synthetic files and Node 20 or newer. The additional page smoke test needs jsdom.

To regenerate the theme on macOS, make [pycgfx](https://github.com/skyfloogle/pycgfx) available at `deps/pycgfx-HEAD`. Install its gltflib and Pillow dependencies in a compatible Python environment and run `bash tools/theme.sh`. The renderer uses Core Text and installed font fallbacks. Other systems can use the provided theme. The four orbiting symbols retain the internal bone names of the prototypes. Each symbol is drawn from geometry, and the public banner contains no original game audio.

## License

The launcher modifications and builder are under GPL-3.0-or-later. See [LICENSE](../LICENSE), the [ScummVM authors](../licenses/AUTHORS), [copyright notices](../licenses/COPYRIGHT) and [component licenses](../licenses/scummvm). Game data and trademarks are not licensed by this project.
