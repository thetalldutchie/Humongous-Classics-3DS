/* Optional UI smoke test. Requires jsdom and the generated offline HTML. */
'use strict';
const fs=require('node:fs');
const {JSDOM}=require('jsdom');
const {strict:assert}=require('node:assert');
const html=fs.readFileSync('Humongous-Builder.html','utf8');
const blobs=[];
const {window:w}=new JSDOM(html,{runScripts:'dangerously',beforeParse(w){
  Object.assign(w,{Blob,TextDecoder,TextEncoder});
  w.URL.createObjectURL=b=>{blobs.push(b);return 'blob:test/'+blobs.length;};
  w.URL.revokeObjectURL=()=>{};
}});
const el=k=>w.document.getElementById(k);
const data=['pajama.he0','pajama.he1'].map(name=>({path:'test/'+name,blob:new Blob(['demo'])}));
(async()=>{
 await w.scan([{label:'disc.iso',files:data},{label:'disc.iso',files:data}]);
 assert.equal(el('list').querySelectorAll('input').length,2);
 assert.match(el('list').textContent,/disc.iso \(2\)/);
 assert.match(el('summary').textContent,/2 games/);
 await el('build').onclick();
 assert.equal(blobs.length,1);
 const bytes=Buffer.from(await blobs[0].arrayBuffer());
 assert.equal(bytes.readUInt32LE(0),0x04034b50);
 assert(bytes.includes(Buffer.from('(2)/pajama.he0')));
 assert.equal(el('links').querySelectorAll('a').length,1);
 el('list').querySelector('input').click();
 assert.match(el('summary').textContent,/1 game selected/);
 assert.equal(el('links').children.length,0);
 el('clear').click();
 assert.equal(el('list').children.length,0);
 assert.equal(el('build').disabled,true);
 assert.equal(el('cancel').hidden,true);
 console.log('Offline HTML, identical input labels, checkboxes, ZIP and reset passed.');
 w.close();
})().catch(err=>{console.error(err);process.exitCode=1;});
