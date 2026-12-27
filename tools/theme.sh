#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p art/{data,thumbs,banner} build assets
cp theme/glyphs.txt art/glyphs.txt
clang++ -std=c++17 -O2 -fobjc-arc -framework Foundation -framework CoreGraphics -framework ImageIO -framework CoreText tools/theme.mm -o build/theme
build/theme
python3 tools/orbit.py
python3 tools/rig.py
COPYFILE_DISABLE=1 tar -czf assets/theme.tar.gz art/data art/icon.png art/icon-small.png art/banner/collection.cgfx
