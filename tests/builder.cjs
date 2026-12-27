/* Synthetic data only. Run with Node >=20. No game files needed. */
'use strict';
const assert=require('node:assert/strict'), HC=require('../builder/core.js'),db=require('../builder/titles.json');
const fs=require('node:fs');
const {spawnSync}=require('node:child_process');
const f=(path,body='room')=>({path,blob:new Blob([body])});
function makeDisc(joliet=false,malformed=false){
  const b=Buffer.alloc(32*2048),d=16*2048,r=20*2048;
  b[d]=joliet?2:1;b.write('CD001',d+1);b[d+6]=1;b.writeUInt16LE(2048,d+128);
  if(joliet)b.write('%/E',d+88);
  b[d+2048]=255;b.write('CD001',d+2049);
  function record(p,name,sector,size,dir=false){
    let n=typeof name==='number'?Buffer.from([name]):joliet?Buffer.from(name,'utf16le').swap16():Buffer.from(name);
    b[p]=33+n.length+(n.length%2===0?1:0);b.writeUInt32LE(sector,p+2);b.writeUInt32LE(size,p+10);
    b[p+25]=dir?2:0;b[p+32]=n.length;n.copy(b,p+33);return p+b[p];
  }
  record(d+156,0,20,2048,true);
  let p=record(r,0,20,2048,true);p=record(p,1,20,2048,true);
  p=record(p,'PAJAMA.HE0;1',21,3);p=record(p,'PAJAMA.HE1;1',malformed?130:22,4);
  p=record(p,'SPYFOX.HE0;1',23,2);record(p,'SPYFOX.(A);1',24,5);
  for(let i=21;i<=24;i++)b.fill(i,i*2048,i*2048+7);
  return new Blob([b]);
}
(async()=>{
  assert.equal(Object.keys(db.titles).length,56);
  for(const joliet of [true,false]){
    const files=await HC.disc(makeDisc(joliet));
    const {games}=HC.detect(files,db);
    assert.deepEqual(games.map(t=>[t.id,t.size]),[['pajama',7],['spyfox',7]]);
    assert.equal(games[0].data.length,2);
    assert.equal(games[1].data.length,2);
    const chosen=HC.allocate(games.concat(games[0]));
    assert.equal(chosen[2].folder,chosen[0].folder+' (2)');
    assert.deepEqual(HC.split(chosen,500).map(q=>q.length),[1,1,1]);
    const zip=await HC.makeZip(chosen);
    const result=spawnSync(process.env.PYTHON||'python3',['-c',
      'import sys,io,zipfile; z=zipfile.ZipFile(io.BytesIO(sys.stdin.buffer.read())); assert len(z.namelist())==6 and z.testzip() is None; assert all(x.startswith("ScummGames/") for x in z.namelist()); assert z.read(z.namelist()[1])==bytes([22])*4'],
      {input:Buffer.from(await zip.arrayBuffer())});
    assert.equal(result.status,0,result.stderr?.toString());
  }
  await assert.rejects(HC.disc(makeDisc(false,true)),/Truncated/);
  await assert.rejects(HC.disc(new Blob(['not a disc'])),/uncompressed/);
  const dataset=[f('one/spyfox.HE0'),f('one/SPYFOX.(A)'),f('one/SpyFox.(B)'),f('one/setup.exe'),
    f('two/Putttijd.he0'),f('two/PUTTTIJD.he1'),f('three/Pajama.he0'),f('three/spyfox.he1'),
    f('unknown/not-in-catalog.he0'),f('unknown/not-in-catalog.he1'),f('three/gamesave.sg1'),
    f('../Pajama.he0'),f('../Pajama.he1'),f('two/secret.txt'),f('two/_private.png')];
  let out=HC.detect(dataset,db);
  assert.deepEqual(out.games.map(g=>[g.id,g.data.length]),[['spyfox',3],['putttime',2]]);
  assert.equal(out.notes.length,2);
  assert.throws(()=>HC.detect(dataset.concat(f('one/SPYFOX.HE0')),db),/Duplicate/);
  await assert.rejects(HC.makeZip(HC.allocate(out.games),()=>{throw Error('Cancelled');}),/Cancelled/);
  assert(!HC.valid('../escape'));assert(!HC.valid('nul.bin'));
  const html=fs.readFileSync(require('node:path').join(__dirname,'../Humongous-Builder.html'),'utf8');
  assert(!/fetch\(|XMLHttpRequest|sendBeacon\(|<script src/i.test(html));
  assert(html.includes("connect-src 'none'"));
  console.log('ISO, Joliet, multi-title, mixed case, ZIP integrity, split, incomplete, duplicate, traversal, offline and cancellation checks passed.');
})().catch(err=>{console.error(err);process.exitCode=1;});
