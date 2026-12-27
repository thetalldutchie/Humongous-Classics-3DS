#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
set -o pipefail
export PROJ="$PWD"
SRC="$PWD/deps/scummvm-2026.2.0"
MAKEROM="${MAKEROM:-makerom}"
mkdir -p build dist
export base="$PROJ/build/Humongous"
sed -e 's/: ScummVM$/: HEClass/' -e 's/\(ProductCode *\): HEClass/\1: CTR-P-HHCE/' -e 's/0xFF321/0xF5C47/' -e 's/StackSize: 0x40000/StackSize: 0x60000/' "$SRC/backends/platform/3ds/app/scummvm.rsf" > "$base.rsf"
smdhtool --create 'Humongous Classics' 'Humongous Entertainment - Classic Collection' 'Unofficial · ScummVM' art/icon.png "$base.smdh" art/icon-small.png
python3 - "$base.smdh" <<'FLAGS'
from pathlib import Path
from struct import unpack_from,pack_into
import sys
p=Path(sys.argv[1])
b=bytearray(p.read_bytes())
assert b[:4]==b'SMDH'
# Region-free SMDH in both the ExeFS icon and the CIA metadata.
pack_into("<I",b,0x2018,0x7fffffff)
# Mark the title as using stereoscopic display in the HOME metadata.
pack_into("<I",b,0x2028,unpack_from("<I",b,0x2028)[0] | 4)
p.write_bytes(b)
FLAGS
# Silent public banner. No media from commercial game discs is used.
python3 - "$base.wav" <<'WAV'
import sys,wave
with wave.open(sys.argv[1],"wb") as w:
    w.setparams((2,2,22050,0,'NONE','not compressed'))
    w.writeframes(bytes(2205*4))
WAV
test -s art/banner/collection.cgfx
if grep -aFq 'opening-audio.pcm' "$SRC/scummvm.elf"; then
   echo 'Temporary test audio capture detected, rebuild the clean engine.' >&2; exit 1
fi
bannertool makebanner -ci art/banner/collection.cgfx -a "$base.wav" -o "$base.bnr"
mkdir -p "$SRC/romfs/he"
cp art/data/*.rgba art/data/type.dat "$SRC/romfs/he/"
cd "$SRC"
params=(-ver 1057 -target t -exefslogo -elf scummvm.elf -rsf "$base.rsf" -banner "$base.bnr" -icon "$base.smdh" -DAPP_ROMFS=romfs/)
"$MAKEROM" -f cxi -o "$base.cxi" "${params[@]}"
"$MAKEROM" -f cia -o "$PROJ/dist/Humongous-Classics-v1.2.1.cia" "${params[@]}"

cd "$PROJ"
python3 tools/verify.py
