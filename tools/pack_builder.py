from pathlib import Path
import json
base=Path(__file__).resolve().parents[1]
src=base/'builder'
def assemble():
    s=(src/'page.html').read_text(encoding='utf-8')
    data=json.loads((src/'titles.json').read_text(encoding='utf-8'))
    for tag,value in [('DB','const DB='+json.dumps(data,ensure_ascii=False,separators=(',',':'))+';'),('CORE',(src/'core.js').read_text(encoding='utf-8')),('UI',(src/'ui.js').read_text(encoding='utf-8'))]:
        assert s.count('/*'+tag+'*/')==1
        s=s.replace('/*'+tag+'*/',value.replace('</script','<\\/script'))
    (base/'Humongous-Builder.html').write_text(s,encoding='utf-8')
if __name__=='__main__':assemble()
