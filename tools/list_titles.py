"""Refresh the documented catalogue without implying edition-wide testing."""
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]
src=(root/'native/catalogue.inc').read_text(encoding="utf-8")
def rows(kind):
    body=src.split(kind+'[] = {',1)[1].split('};',1)[0].strip()
    return [json.loads('['+s.strip().rstrip(',')[1:-1]+']') for s in body.splitlines()]

groups=rows('Series series')
games=rows('GameInfo catalogue')
checked=set('pajama pajama2 pajama3 spyfox spyfox2 freddi2 freddi3 freddi4 freddicove maze water puttzoo putttime puttcircus puttrace dog'.split())
restore=set('pajama pajama2 pajama3 spyfox freddi2 freddi3 freddi4 freddicove puttzoo putttime puttrace'.split())
assert len(games)==56 and len(groups)==11
assert restore <= checked <= {g[0] for g in games}
head="""# Game compatibility

**56 catalogue entries in 11 groups.** This includes activities, sports games and one interactive catalogue. You can own a single game or any combination. The launcher shows only the titles it detects.

## How to read the list

- **Launch checked** means a Dutch Windows copy reached its introduction or gameplay, opened the pause screen and returned to the library in Azahar during the 1.2 series. It does not imply a full playthrough.
- **Listed** means the game has a launcher entry. This build has no play test recorded for it.
- **Save and load** means a slot was written and a saved scene was opened during these checks. **Save only** means the write was observed but the final restore was not verified. A dash means no verified save result. Some arcade games have no adventure-style save slots.
- Results apply to the particular editions tried. A translation, reissue or demo might use different files and shortcuts. The Windows importer uses filenames. The 3DS uses ScummVM detection. Neither method certifies that all required media are present.

Use data from your own copies. A game's language and the region of the console are independent. Console language controls the launcher by default. Names and descriptions use available translations for the detected game and fall back to English.

**Outside this catalogue** are Pajama Sam 4, Putt-Putt: Pep’s Birthday Surprise, console ports, and titles from unrelated engines. The Windows builder does not pack arbitrary Mac, DOS or mobile editions. No guarantee is made for fan translations or modified games.

[Installation and controls](../README.md) · [Saving and loading](SAVES.md) · [ScummVM game files](https://docs.scummvm.org/en/latest/use_scummvm/game_files.html)
"""
out=[head]
for n,(title,_) in enumerate(groups):
    group=[g for g in games if g[1]==n]
    out += [f'## {title}', '', '| Title | Game ID | Windows test | Saves |','| --- | --- | --- | --- |']
    for game,_,name,_ in group:
        label='Launch checked' if game in checked else 'Listed'
        saves='Save and load' if game in restore else ('Save only' if game=='puttcircus' else '—')
        out.append(f'| {name} | `{game}` | {label} | {saves} |')
    out.append('')
out.append('The public release includes the launcher and engine only. See [testing](TESTING.md) for what was checked on each build.')
(root/'docs/COMPATIBILITY.md').write_text('\n'.join(out)+'\n',encoding='utf-8')
