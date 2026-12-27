/* Humongous Classics SD card builder. GPL-3.0-or-later. Runs locally. */
'use strict';
const HC = (() => {
  const block = 2048, chunk = 1024 * 1024;
  const encoder = new TextEncoder();
  const latin = new TextDecoder('windows-1252'), wide = new TextDecoder('utf-16be');
  const view = bytes => new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
  const bytes = async b => new Uint8Array(await b.arrayBuffer());
  const fold = s => s.normalize('NFC').toLowerCase();
  const clean = s => s.replace(/[<>:"/\\|?*\x00-\x1f]/g,'-').trim().replace(/[. ]+$/g,'').slice(0,84);
  const valid = s => Boolean(s && s.length<=180 && s!=='.' && s!=='..' && !/[<>:"/\\|?*\x00-\x1f]|[. ]$/.test(s) && !/^(con|prn|aux|nul|com\d|lpt\d)(?:\.|$)/i.test(s));
  function pathParts(path) {
    const parts=path.split('/');
    if (parts.length>32 || !parts.every(valid)) throw new Error('Invalid disc or file path.');
    return parts;
  }
  async function disc(file) {
    // ISO 9660 and Joliet, 2048-byte sectors. Consult only the directory
    // records. No mounting, executable files or network requests are needed.
    const sector = n => file.slice(n*block,(n+1)*block);
    let primary=null, joliet=null;
    for(let i=16;i<80;i++){
      const d=await bytes(sector(i));
      if (d.length!==block) break;
      if (latin.decode(d.subarray(1,6))!=='CD001') continue;
      if (d[0]===255) break;
      if (d[0]===1) primary=d;
      if (d[0]===2 && ['%/@','%/C','%/E'].includes(latin.decode(d.subarray(88,91)))) joliet=d;
    }
    const desc=joliet||primary;
    if(!desc || view(desc).getUint16(128,true)!==block)
      throw new Error('Use an uncompressed ISO 9660 or Joliet disc, or choose its extracted folder.');
    function extent(d,pos) {
      const v=view(d), start=(v.getUint32(pos+2,true)+d[pos+1])*block, len=v.getUint32(pos+10,true);
      if(start+len>file.size || d[pos+26]!==0 || d[pos+27]!==0 || (d[pos+25]&128))
        throw new Error('Truncated or multi-extent disc. Extract it locally first.');
      return {start,len};
    }
    const stack=[{...extent(desc,156),prefix:''}], seen=new Set(), files=[];
    let scanned=0,records=0;
    while(stack.length) {
      const {start,len,prefix}=stack.pop();
      if(seen.has(start))continue;
      seen.add(start);scanned+=len;
      if(seen.size>5000 || len>16*chunk || scanned>64*chunk) throw new Error('Disc directory limit exceeded.');
      const d=await bytes(file.slice(start,start+len));
      for(let pos=0;pos<len;){
        const n=d[pos];
        if(!n){pos=(Math.floor(pos/block)+1)*block;continue;}
        if(++records>100000 || pos+n>len || n<34 || d[pos+32]+33>n) throw new Error('Invalid disc directory record.');
        const part=d.subarray(pos+33,pos+33+d[pos+32]);
        if(!(part.length===1 && part[0]<=1)) {
          const name=(joliet?wide:latin).decode(part).replace(/;\d+$/,'').replace(/\.$/,'');
          if(valid(name)&&!name.startsWith('.') && name!=='__MACOSX') {
            const path=prefix+name;
            pathParts(path);
            const child=extent(d,pos);
            if(d[pos+25]&2) stack.push({...child,prefix:path+'/'});
            else files.push({path,blob:file.slice(child.start,child.start+child.len)});
          }
        }
        pos+=n;
      }
    }
    return files;
  }
  const indexPattern=/^(.+)\.(he0|000)$/i;
  const dataPattern=/\.(he[0-9a-z]|\([a-z]\)|\d{3}|la[0-9]|tlk|sou|bun|smk|dxa|san|wav|voc|ogg|mp3|flac|aif|aiff|bik|mus|snd|mid|midi|sfx|cup|wiz|glu|fnt|bnd|u32|h[ab][0-9]|hea|heb|h13)$/i;
  function detect(files,db,source='Selection'){
    const dirs=new Map(), games=[], notes=[];
    let setups=false;
    for(const f of files) {
      let parts;
      try{parts=pathParts(f.path);}catch{continue;}
      if(parts.some(v=>v.startsWith('.')||v==='__MACOSX')) continue;
      const name=parts.pop(), path=parts.join('/');
      if(/\.exe$/i.test(name))setups=true;
      if(!dataPattern.test(name)||!f.blob.size)continue;
      if(!dirs.has(path)) dirs.set(path,new Map());
      const m=dirs.get(path);
      if(m.has(fold(name))) throw new Error('Duplicate filenames on a FAT32 card in '+(path||source));
      m.set(fold(name),{name,blob:f.blob});
    }
    for(const [path,table] of dirs) {
      const indexes=[...table.keys()].filter(name=>indexPattern.test(name));
      for(const index of indexes) {
        const [,stem,kind]=index.match(indexPattern);
        const ids=Object.prototype.hasOwnProperty.call(db.aliases,stem)?db.aliases[stem]:[];
        if(!ids.length) {notes.push(table.get(index).name+' is not in this builder’s Windows list. Check the original folder with the launcher.');continue;}
        const suffixes=kind==='000'?['.001']:['.he1','.(a)','.hea'];
        if(!suffixes.some(s=>table.has(stem+s))){
          notes.push(table.get(index).name+' has no matching room data. Select the complete game folder.');continue;
        }
        const data=[];
        for(const [key,f] of table) {
          const owner=indexes.find(i=>key.slice(0,key.lastIndexOf('.'))===i.slice(0,i.lastIndexOf('.')));
          if(owner && owner!==index)continue;
          if(!owner && /\.(he[0-9a-z]|\([a-z]\)|\d{3})$/i.test(key) && indexes.length>1)continue;
          if(f.blob.size>0xffffffff) throw new Error('A file exceeds the FAT32 file size limit.');
          data.push(f);
        }
        const label=ids.length===1?db.titles[ids[0]]:table.get(index).name;
        const id=ids.length===1?ids[0]:stem;
        const dir=clean(label.replace(/: /g,' - ')) || clean(stem);
        games.push({source,path,stem,id,dir,label,data,selected:true,size:data.reduce((sum,f)=>sum+f.blob.size,0)});
      }
    }
    if(!games.length && setups) notes.push('This looks like an installer disc. Use the optional Inno helper or choose the installed game directory.');
    else if(!games.length && !notes.length)notes.push('No compatible Windows game data found. Look for an HE0 index and its HE1 or (A) data.');
    return {games,notes};
  }
  function allocate(games,taken=[]) {
    const reserved=new Set(taken.map(fold));
    return games.map(g=>{
      let folder=g.dir;
      if(!valid(folder))throw new Error('Invalid folder name.');
      for(let i=2;reserved.has(fold(folder));i++) folder=g.dir+' ('+i+')';
      reserved.add(fold(folder));
      return {...g,folder};
    });
  }
  const crcTable=Uint32Array.from({length:256},(_,c)=>{
    for(let i=0;i<8;i++)c=(c&1)?0xedb88320^(c>>>1):c>>>1;
    return c>>>0;
  });
  async function crc32(blob,progress) {
    let c=0xffffffff;
    for(let i=0;i<blob.size;i+=chunk) {
      const b=await bytes(blob.slice(i,i+chunk));
      for(let j=0;j<b.length;j++) c=crcTable[(c^b[j])&255]^(c>>>8);
      progress(b.length);
    }
    return (~c)>>>0;
  }
  const cost=g=>g.data.reduce((x,f)=>x+f.blob.size+76+2*encoder.encode('ScummGames/'+g.folder+'/'+f.name).length,0);
  function split(games,limit=3500*chunk) {
    const parts=[];let current=[],size=22,count=0;
    for(const game of games){
      const sizeOfGame=cost(game);
      if(sizeOfGame+22>limit || game.data.length>65000)throw new Error('This game is too large for ZIP32. Copy its directory manually.');
      if(size+sizeOfGame>limit || count+game.data.length>65000){parts.push(current);current=[];size=22;count=0;}
      current.push(game);size+=sizeOfGame;count+=game.data.length;
    }
    if(current.length)parts.push(current);
    return parts;
  }
  // ZIP32 store mode. Blobs reference the original file slices rather than
  // loading a multi-gigabyte collection in memory. Split only between games.
  async function makeZip(games,progress=()=>{}){
    const files=[],central=[];let pos=0,cdSize=0;
    if(!games.length || split(games).length!==1)throw new Error('Split the collection first.');
    for(const g of games) for(const f of g.data) {
      const path='ScummGames/'+g.folder+'/'+f.name;
      pathParts(path);
      const name=encoder.encode(path);
      const crc=await crc32(f.blob,n=>progress(n,path));
      const local=new Uint8Array(30+name.length),lh=view(local);
      lh.setUint32(0,0x04034b50,true);lh.setUint16(4,20,true);
      lh.setUint16(6,0x0800,true);lh.setUint16(12,0x5021,true);
      lh.setUint32(14,crc,true);lh.setUint32(18,f.blob.size,true);lh.setUint32(22,f.blob.size,true);
      lh.setUint16(26,name.length,true);local.set(name,30);
      const dir=new Uint8Array(46+name.length),dh=view(dir);
      dh.setUint32(0,0x02014b50,true);dh.setUint16(4,20,true);
      dir.set(local.subarray(4,30),6);dh.setUint32(42,pos,true);dir.set(name,46);
      files.push(local,f.blob);central.push(dir);pos+=local.length+f.blob.size;cdSize+=dir.length;
    }
    const end=new Uint8Array(22),eh=view(end);
    eh.setUint32(0,0x06054b50,true);eh.setUint16(8,central.length,true);eh.setUint16(10,central.length,true);
    eh.setUint32(12,cdSize,true);eh.setUint32(16,pos,true);
    return new Blob([...files,...central,end],{type:'application/zip'});
  }
  return {disc,detect,allocate,split,makeZip,valid,fold};
})();
if(typeof module!=='undefined')module.exports=HC;
