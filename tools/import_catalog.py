"""Generate the portable list of filenames from the pinned ScummVM tables."""
import json,re,sys
from pathlib import Path
src = Path(sys.argv[1]) / 'engines/scumm/detection_tables.h'
root=Path(__file__).resolve().parents[1]
table=(root/'native/catalogue.inc').read_text().split('GameInfo catalogue[] = {')[1].split('};')[0]
titles={i:t for i,n,t,d in (json.loads(row.rstrip(',').replace('{','[',1).rsplit('}',1)[0]+']') for row in table.strip().splitlines())}
aliases={}
for i,name in re.findall(r'\{\s*"([^"]+)",\s*"([^"]+)",\s*kGenHEPC,',src.read_text()):
    if i.lower() in titles:
        aliases.setdefault(name.lower(),[]).append(i.lower())
for i in titles: aliases.setdefault(i,[i])
aliases={k:sorted(set(v)) for k,v in aliases.items()}
assert len(titles)==56
(root/'builder/titles.json').write_text(json.dumps(dict(titles=titles,aliases=aliases),sort_keys=True,indent=2,ensure_ascii=False)+'\n')
print(len(titles),'catalog entries,',len(aliases),'names')
