#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p deps build dist
: "${DEVKITPRO:?Install devkitPro and set DEVKITPRO. See docs/BUILD.md}"
export DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}"
export CTRULIB="${CTRULIB:-$DEVKITPRO/libctru}"
export PORTLIBS="${PORTLIBS:-$DEVKITPRO/portlibs/3ds}"
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PORTLIBS/bin:$PATH"
export PKG_CONFIG_LIBDIR="$PORTLIBS/lib/pkgconfig"
export LC_ALL=C
export PYTHONUTF8=1
for tool in python3 arm-none-eabi-gcc make tar bannertool smdhtool "${MAKEROM:-makerom}"; do
  command -v "$tool" >/dev/null || { echo "Missing $tool. See docs/BUILD.md" >&2; exit 1; }
done
archive=deps/scummvm.tar.xz
src=deps/scummvm-2026.2.0
if [[ ! -s "$archive" ]]; then
  curl -fL --retry 2 -o "$archive.part" 'https://downloads.scummvm.org/frs/scummvm/2026.2.0/scummvm-2026.2.0.tar.xz'
  mv "$archive.part" "$archive"
fi
python3 - "$archive" <<'PY'
import sys, hashlib
h=hashlib.sha256()
with open(sys.argv[1],"rb") as f:
    for b in iter(lambda:f.read(1048576), b""): h.update(b)
if h.hexdigest()!="4e10ed977daa36780c97a9b3bd7c124842f5ed9b0bfea4e8e35eda4658fa60f3":
    raise SystemExit("Incorrect ScummVM source archive. See docs/BUILD.md.")
PY
[[ -f "$src/configure" ]] || tar -xJf "$archive" -C deps
tar -xzf assets/theme.tar.gz
python3 tools/integrate.py
(
  cd "$src"
  if [[ ! -f config.mk || "${RECONFIGURE:-0}" == 1 ]]; then
    CXXFLAGS="-std=gnu++17" ./configure --host=3ds --disable-all-engines \
      --enable-engine=scumm,he --disable-detection-full --disable-debug \
      --enable-release --enable-optimizations --disable-imgui \
      --with-freetype2-prefix="$PORTLIBS"
    if [[ ! -e "$PORTLIBS/lib/libbz2.a" ]]; then
      python3 -c 'from pathlib import Path;p=Path("config.mk");p.write_text(p.read_text().replace(" -lbz2 "," "))'
    fi
  fi
  make -j"${JOBS:-6}" scummvm.elf
  if [[ ! -f romfs/fonts.dat ]]; then make romfs; fi
)
bash tools/package.sh
python3 tools/pack_builder.py
echo 'Finished. See dist/ and Humongous-Builder.html.'
