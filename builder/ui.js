'use strict';
const byId=id=>document.getElementById(id);
let games=[],urls=[],working=false,cancelled=false;
const mb=n=>n<1048576?Math.ceil(n/1024)+' KB':(n/1048576).toFixed(1)+' MB';
const selected=()=>HC.allocate(games.filter(g=>g.selected));
function message(s){byId('status').textContent=s;}
function note(s){let p=document.createElement('p');p.className='note';p.textContent=s;byId('notes').append(p);}
function resetLinks(){
  urls.forEach(url=>URL.revokeObjectURL(url));urls=[];byId('links').replaceChildren();
}
function totals(){
  const list=selected();
  byId('summary').textContent=list.length?(list.length+' game'+(list.length===1?'':'s')+' selected · '+mb(list.reduce((n,g)=>n+g.size,0))):'No games selected';
  byId('build').disabled=working||!list.length;
  byId('clear').disabled=working||(!games.length&&!byId('notes').children.length);
}
function lock(on){
  working=on;
  byId('addIso').disabled=byId('addFolder').disabled=on;
  byId('cancel').hidden=!on;
  document.querySelectorAll('#list input').forEach(el=>el.disabled=on);
  if(!on)byId('progress').hidden=true;
  totals();
}
function render(){
  const list=byId('list');list.replaceChildren();byId('empty').hidden=!!games.length;
  games.forEach(g=>{
    const row=document.createElement('label'),box=document.createElement('input'),holder=document.createElement('span');
    const name=document.createElement('b'),detail=document.createElement('small'),size=document.createElement('small');
    box.type='checkbox';box.checked=g.selected;box.onchange=()=>{g.selected=box.checked;resetLinks();totals();message('Ready to build');};
    name.textContent=g.label;detail.textContent=[g.source,g.path].filter(Boolean).join(' / ')+' · '+g.data.length+' files';
    size.textContent=mb(g.size);holder.append(name,detail);row.className='row';row.append(box,holder,size);list.append(row);
  });totals();
}
async function scan(sources){
  if(working||!sources.length)return;
  lock(true);cancelled=false;resetLinks();byId('notes').replaceChildren();
  let added=0;
  try{
    for(const src of sources){
      if(cancelled)break;
      try{
        message('Reading '+src.label+'…');
        const files=src.files||await HC.disc(src.file);
        if(cancelled)break;
        const found=HC.detect(files,DB,src.label);
        // Different language editions can have identical file names and sizes.
        // Never discard a second selected disc on its file metadata alone.
        let display=src.label;
        for(let i=2;games.some(g=>g.source===display);i++) display=src.label+' ('+i+')';
        if(display!==src.label && found.games.length)
          note('Listed '+display+' separately. Clear any duplicate games you do not need.');
        for(const game of found.games){
          game.source=display;games.push(game);added++;
        }
        found.notes.slice(0,8).forEach(n=>note(src.label+' — '+n));
        if(found.notes.length>8)note('There are '+(found.notes.length-8)+' more unsupported or incomplete folders.');
      }catch(e){note(src.label+' — '+e.message);}
    }
    message(cancelled?'Scan stopped':added?'Check the list, then build your ZIP.':'No new games found');
  }finally{render();lock(false);}
}
const isos=files=>Array.from(files).filter(f=>/\.iso$/i.test(f.name)).map(file=>({label:file.name,file}));
byId('addIso').onclick=()=>byId('iso').click();
byId('addFolder').onclick=()=>byId('folder').click();
byId('iso').onchange=e=>{const src=isos(e.target.files);e.target.value='';scan(src);};
byId('folder').onchange=e=>{
  const all=Array.from(e.target.files);
  const input=all.filter(f=>!/\.iso$/i.test(f.name)).map(blob=>({path:blob.webkitRelativePath||blob.name,blob}));
  const src=isos(all);if(input.length)src.push({label:'Folder',files:input});
  e.target.value='';scan(src);
};
document.ondragover=e=>{e.preventDefault();if(!working)document.body.classList.add('drag');};
document.ondragleave=e=>{if(!e.relatedTarget)document.body.classList.remove('drag');};
document.ondrop=e=>{e.preventDefault();document.body.classList.remove('drag');if(working)return;
  const src=isos(e.dataTransfer.files);if(src.length)scan(src);else message('To add a directory, use Add folder.');};
byId('clear').onclick=()=>{games=[];resetLinks();byId('notes').replaceChildren();render();message('Ready for your first game');};
byId('cancel').onclick=()=>{cancelled=true;message('Stopping…');};
byId('build').onclick=async()=>{
  const inputs=selected();if(working||!inputs.length)return;
  lock(true);cancelled=false;resetLinks();const bar=byId('progress');bar.hidden=false;bar.value=0;
  const total=inputs.reduce((n,g)=>n+g.size,0);let done=0;
  try {
    const batches=HC.split(inputs);
    for(let i=0;i<batches.length;i++){
      const zip=await HC.makeZip(batches[i],(n,path)=>{
        if(cancelled)throw new Error('Build cancelled.');
        done+=n;bar.value=done/total;
        message(Math.floor(100*done/total)+'% · '+path.split('/').pop());
      });
      const link=document.createElement('a');
      link.href=URL.createObjectURL(zip);urls.push(link.href);
      link.download='ScummGames'+(batches.length>1?'-'+(i+1):'')+'.zip';
      link.className='download';
      link.textContent='Download '+link.download+' · '+mb(zip.size);
      byId('links').append(link);
    }
    message(batches.length===1?'Ready. Download and extract before copying.':'Download and extract each ZIP. Merge the ScummGames folders.');
  }catch(e){resetLinks();message(e.message);}
  finally{lock(false);}
};
window.addEventListener('pagehide',resetLinks);render();
