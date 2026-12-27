#!/usr/bin/env python3
"""Stage unprotected Inno Setup game data for the offline SD card builder.

Use with a folder of extracted disc contents, or with one or more local setup
files. Installer code is never executed. Requires Python 3.9+ and innoextract.
"""
import argparse
import base64
import binascii
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

DATA = re.compile(r'\.(?:he[0-9a-z]|\([a-z]\)|[0-9]{3}|la[0-9]|tlk|sou|bun|smk|dxa|san|wav|voc|ogg|mp3|flac|aif|aiff|bik|mus|snd|mid|midi|sfx|cup|wiz|glu|fnt|bnd|u32|h[ab][0-9]|h13)$', re.I)
MAX_INPUT = 4400 * 1024**2

def wrapped_setup(src, dest):
    """Some compilation discs store the ordinary setup as Base64 in a wrapper."""
    with src.open('rb') as raw:
        prefix=raw.read(3000000)
        start=prefix.find(b'[SWASH]')
        if start<0:
            return src
        raw.seek(start+7)
        pending=b''
        first=True
        # The closing marker can straddle two reads. The '[' delimiter
        # is never a member of the Base64 alphabet.
        with dest.open('xb') as out:
            while True:
                block=raw.read(1024*1024)
                piece,marker,tail=block.partition(b'[')
                if marker and not (tail+raw.read(7)).startswith(b'SWASH2]'):
                    raise ValueError('Unrecognized compilation wrapper')
                pending+=b''.join(piece.split())
                n=len(pending) if marker or not block else len(pending)//4*4
                data=base64.b64decode(pending[:n]+b'='*((-n)%4),validate=True)
                pending=pending[n:]
                if first and data:
                    # Only remove the menu stub when a self-contained
                    # installer starts at a later offset.
                    skip=data.find(b'MZP\x00',1)
                    if skip>0:
                        data=data[skip:]
                    first=False
                out.write(data)
                if marker: break
                if not block: raise ValueError('Incomplete compilation wrapper')
            if first:raise ValueError('Empty setup payload')
        return dest

def safe_name(text):
    return re.sub(r'[^\w .()-]+','_',text)[:70].strip(' .') or 'Disc'

def process(src,output,extractor):
    if src.is_symlink() or src.stat().st_size>MAX_INPUT:
        raise ValueError('Unsupported file or size')
    with tempfile.TemporaryDirectory(prefix='hc-inno-') as scratch:
        tmp=Path(scratch)
        setup=wrapped_setup(src,tmp/'game.exe')
        stage=tmp/'extracted'
        stage.mkdir()
        result=subprocess.run([extractor,'--silent','--exclude-temp','--output-dir',str(stage),str(setup)],
                stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,timeout=300)
        if result.returncode:
            raise ValueError('Unsupported installer, incomplete media or an extraction error')
        indexes=[p for p in stage.rglob('*') if p.suffix.lower() in ('.he0','.000') and p.is_file() and not p.is_symlink()]
        folders=sorted(set(p.parent for p in indexes))
        if not folders:
            raise ValueError('No supported Windows game indexes found')
        written=0
        for parent in folders:
            if stage not in parent.resolve().parents and parent.resolve()!=stage:
                raise ValueError('Invalid data path')
            label=safe_name(src.parent.name+' - '+src.stem)
            for i in range(1,10000):
                dest=output/(label if i==1 else label+' ('+str(i)+')')
                try:
                    dest.mkdir()
                    break
                except FileExistsError:continue
            else:raise ValueError('Too many folders with this name')
            for p in parent.iterdir():
                if p.is_file() and not p.is_symlink() and DATA.search(p.name) and not re.search(r'[\\/:*?"<>|\x00-\x1f]',p.name):
                    with p.open('rb') as data,(dest/p.name).open('xb') as out:
                        shutil.copyfileobj(data,out,1024*1024)
                    written+=1
        return written

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sources',nargs='+',type=Path,help='Local extracted disc folders or .exe files')
    parser.add_argument('-o','--output',type=Path,required=True,help='New, empty staging directory, outside the input')
    args=parser.parse_args()
    tool=shutil.which('innoextract')
    if not tool:parser.error('Install innoextract first. See the builder guide.')
    output=args.output.resolve()
    sources=[]
    for src in args.sources:
        src=src.resolve()
        if not src.exists():parser.error('Input does not exist: '+str(src))
        if src in output.parents or output==src:parser.error('Choose an output outside the source.')
        if src.is_dir():
            sources.extend(p for p in src.rglob('*') if p.is_file() and not p.is_symlink() and p.suffix.lower()=='.exe')
        elif src.suffix.lower()=='.exe':sources.append(src)
        else:parser.error('Extract the disc locally first or select its installed game folder.')
    if not sources:parser.error('No .exe files. Try Add folder in the browser builder.')
    if output.exists():parser.error('Output already exists. Pick a fresh directory.')
    output.mkdir(parents=True)
    total=0
    for src in sorted(set(sources)):
        print('Checking',src.name,flush=True)
        try:
            n=process(src,output,tool);total+=n;print('Staged',n,'data files')
        except (ValueError,binascii.Error,OSError,subprocess.TimeoutExpired) as exc:print('Skipped',src.name,'-',exc,file=sys.stderr)
    print(total,'files staged. Use Add folder in Humongous-Builder.html to check and package these games.')
    return 0 if total else 1
if __name__=='__main__': raise SystemExit(main())
