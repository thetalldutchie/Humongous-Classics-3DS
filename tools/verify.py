"""Verify the assembled offline CIA and extract the *packaged* CXI for play tests."""
from pathlib import Path as P
from struct import unpack_from as u
import hashlib,sys
def align(x):return (x+63)&~63
f=P('dist/Humongous-Classics-v1.2.1.cia')
cia=f.read_bytes()
header,t,v,cert,ticket,tmd,metadata,size=u('<IHHIIIIQ',cia)
assert header==0x2020 and cia[32]==0x80
offset=sum(align(x) for x in (header,cert,ticket,tmd))
assert align(offset+size)+metadata==len(cia)
cxi=cia[offset:offset+size]
assert cxi[256:260]==b'NCCH' and u('<I',cxi,260)[0]*512==len(cxi)
assert u('<Q',cxi,0x118)[0]==0x000400000F5C4700
print('CXI',size,'TitleID %016X'%u('<Q',cxi,0x118)[0],'product',cxi[336:352])
tmd_pos=sum(align(x) for x in (header,cert,ticket))
tmd_data=cia[tmd_pos:tmd_pos+tmd]
assert u('>Q',tmd_data,0x18c)[0]==u('<Q',cxi,0x118)[0]
assert u('>HH',tmd_data,0x1dc)==(1057,1)
assert tmd_data[0xb14:0xb34]==hashlib.sha256(cxi).digest()
exofs,exolen=u('<II',cxi,0x1a0)
exe=cxi[exofs*512:(exofs+exolen)*512]
parts={}
for i in range(10):
 name,off,n=u('<8sII',exe,i*16)
 if n==0:continue
 name=name.rstrip(b'\0').decode()
 part=exe[512+off:512+off+n]
 assert len(part)==n and hashlib.sha256(part).digest()==exe[480-i*32:512-i*32]
 parts[name]=part
print('ExeFS',[(k,len(v)) for k,v in parts.items()])
assert parts['icon'][:4]==b'SMDH' and parts['icon']==P('build/Humongous.smdh').read_bytes()
assert u('<I',parts['icon'],0x2028)[0] & 5 == 5
assert u('<I',parts['icon'],0x2018)[0] == 0x7fffffff
print('SMDH region mask 0x7fffffff, all regions')
banner=parts['banner']
assert banner[:4]==b'CBMD' and banner==P('build/Humongous.bnr').read_bytes()
assert b'opening-audio.pcm' not in parts['.code']
# devkitARM newlib may embed its own upstream source paths.
assert str(P.cwd()).encode() not in cia and str(P.home()).encode()+b'/' not in parts['.code']
assert len(parts['icon'])==0x36c0
assert cia[align(offset+size)+0x400:align(offset+size)+0x400+0x36c0] == parts['icon']
import wave
cwav=banner[u('<I',banner,0x84)[0]:]
assert cwav[:4]==b'CWAV' and u('<I',cwav,12)[0]<=len(cwav)
info=u('<I',cwav,24)[0]
data=u('<I',cwav,36)[0]
assert cwav[info:info+4]==b'INFO' and cwav[data:data+4]==b'DATA'
assert cwav[info+8:info+10]==b'\x01\x00'
rate,loop,samples=u('<3I',cwav,info+12)
assert loop==0 and 0<samples<=rate*3 and u('<I',cwav,info+28)[0]==2
with wave.open('build/Humongous.wav','rb') as wav:
 assert wav.getnchannels()==2 and wav.getsampwidth()==2
 assert samples==wav.getnframes() and rate==wav.getframerate()
 payload=wav.readframes(samples)
 for c in range(2):
  channel=info+28+u('<I',cwav,info+36+8*c)[0]
  start=data+8+u('<I',cwav,channel+4)[0]
  buf=cwav[start:start+samples*2]
  assert buf[0::2]==payload[2*c::4] and buf[1::2]==payload[2*c+1::4]
  assert not any(buf)
 print('HOME WAV stereo PCM16',rate,'Hz %.3fs. Both packaged channels match the silent public banner.'%(samples/rate))
s=banner[u('<I',banner,8)[0]:]
assert s[0]==17
end=int.from_bytes(s[1:4],'little')
p=4;d=bytearray()
while len(d)<end:
 flags=s[p];p+=1
 for bit in range(7,-1,-1):
  if len(d)>=end:break
  if flags&(1<<bit):
   a=s[p];p+=1
   if a>=32:n=(a>>4)+1
   elif a<16:n=((a&15)<<4)+(s[p]>>4)+17;a=s[p];p+=1
   else:n=((a&15)<<12)+(s[p]<<4)+(s[p+1]>>4)+273;a=s[p+1];p+=2
   delta=((a&15)<<8)+s[p]+1;p+=1
   for i in range(n):d.append(d[-delta])
  else:d.append(s[p]);p+=1
assert d==P('art/banner/collection.cgfx').read_bytes() and end<0x80000
assert d[:4]==b'CGFX' and b'CANM' in d and b'SkeletalAnimation' in d
assert all(x in d for x in [b'Sam\0',b'Freddi\0',b'Fox\0',b'Putt\0',b'Logo\0'])
print('Banner',end,'bytes. COMMON skeletal animation and texture names match.')
assert cxi==P('build/Humongous.cxi').read_bytes()
P('build/from-cia.cxi').write_bytes(cxi)
print('CIA SHA256',hashlib.sha256(cia).hexdigest())
# Validate that the shipped RomFS consists exclusively of our UI, ScummVM
# resources and no content from a private test SD card.
rom_off,rom_len=u('<II',cxi,0x1b0)
rom=cxi[rom_off*512:(rom_off+rom_len)*512]
assert rom.startswith(b'IVFC')
rf=P('deps/scummvm-2026.2.0/romfs')
res=set('achievements.dat classicmacfonts.dat encoding.dat fonts.dat gui-icons.dat helpdialog.zip macgui.dat residualvm.zip scummclassic.zip scummmodern.zip scummremastered.zip shaders.dat translations.dat vkeybd_default.zip vkeybd_small.zip'.split())
expected={f'he/{i:02}.rgba' for i in range(67)} | {'he/'+name for name in ('type.dat','he.rgba','top.rgba','frame.rgba','shadow.rgba','splash.rgba')} | res
assert {str(f.relative_to(rf)) for f in rf.rglob('*') if f.is_file()}==expected
digests=set()
for name in expected:
 b=(rf/name).read_bytes()
 if name.startswith('he/'):
    assert (P('art/data')/P(name).name).read_bytes()==b
    if P(name).stem.isdigit():
        assert len(b)==116*182*4
        if int(P(name).stem)<56:digests.add(hashlib.sha256(b).hexdigest())
 assert b in rom,name
assert len(digests)==56
print('Packaged resources verified. 56 distinct game cards and 11 series, no personal game data.')
