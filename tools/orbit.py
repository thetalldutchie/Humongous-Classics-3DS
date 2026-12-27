"""Generate a repeating rigid-node orbit for the HOME Menu banner."""
from pathlib import Path
import json,struct,math
from math import sin,cos,pi
out=Path('art/banner')
data=bytearray()
doc=dict(asset=dict(version='2.0',generator='Humongous Classics'),scene=0,scenes=[{'nodes':[]}],nodes=[],meshes=[],materials=[],samplers=[dict(magFilter=9729,minFilter=9729,wrapS=33071,wrapT=33071)],textures=[],images=[],animations=[dict(name='COMMON',samplers=[],channels=[])],bufferViews=[],accessors=[])
def acc(rows,fmt='f',target=None):
    rows=list(rows)
    dim=len(rows[0]); n=len(rows)
    while len(data)%4:data.append(0)
    offset=len(data)
    for r in rows:data.extend(struct.pack('<'+fmt*dim,*r))
    view=dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset)
    if target:view.update(target=target)
    doc['bufferViews'].append(view)
    doc['accessors'].append(dict(bufferView=len(doc['bufferViews'])-1,byteOffset=0,componentType={'f':5126,'H':5123}[fmt],count=n,type=['','SCALAR','VEC2','VEC3','VEC4'][dim],min=list(map(min,zip(*rows))),max=list(map(max,zip(*rows)))))
    return len(doc['accessors'])-1
# Front faces point towards +z. Camera at (0,1,44.786), vertical FOV 30 degrees.
nrm=acc([(0,0,1)]*4,target=34962)
indices=acc([(i,) for i in [0,1,2,0,2,3]],'H',34963)
samples=144
times=acc([(12*i/samples,) for i in range(samples+1)])
layout={row[0]:list(map(int,row[1:])) for row in (l.split() for l in (out/'layout.txt').read_text().splitlines())}
# World dimensions based on the visible shape of the supplied artwork, not the
# rectangular texture. Keep the 12-second period. Scale the entire orbit to 75%.
scale=.75
sizes=[]
for name,dimension,in_width in [('Sam',10.4,False),('Freddi',9.2,False),('Fox',10.3,False),('Putt',10.32,True),('Logo',20.95,True)]:
    w,h=layout[name][:2]
    k=dimension*scale/(w if in_width else h)
    sizes.append((name,w*k,h*k))
def position(i,t):
    a=2*pi*t+i*.5*pi
    if i==4:return (0,7.63*scale+.55,1.20*scale)
    return (11.85*scale*sin(a),-1.48-.83*cos(a),9.2*scale*cos(a))
for i,(name,w,h) in enumerate(sizes):
    _,_,tw,th,x,y,cw,ch=layout[name]
    u0,u1=x/tw,(x+cw)/tw
    v0,v1=y/th,(y+ch)/th
    uv=acc([(u0,v1),(u1,v1),(u1,v0),(u0,v0)],target=34962)
    doc['scenes'][0]['nodes'].append(i)
    doc['nodes'].append(dict(name=name,mesh=i,translation=position(i,0)))
    doc['images'].append(dict(name=name,uri=name+'.png'))
    doc['textures'].append(dict(sampler=0,source=i))
    doc['materials'].append(dict(name=name+'Mat',alphaMode='BLEND',pbrMetallicRoughness=dict(baseColorTexture=dict(index=i,texCoord=0),metallicFactor=0,roughnessFactor=1)))
    pos=acc([(x*w*.5,y*h*.5,0) for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]],target=34962)
    doc['meshes'].append(dict(name=name+'Mesh',primitives=[dict(mode=4,indices=indices,attributes=dict(POSITION=pos,NORMAL=nrm,TEXCOORD_0=uv),material=i)]))
    if i!=4:
        positions=acc([position(i,(k%samples)/samples) for k in range(samples+1)])
        anim=doc['animations'][0]
        anim['samplers'].append(dict(interpolation='LINEAR',input=times,output=positions))
        anim['channels'].append(dict(sampler=i,target=dict(node=i,path='translation')))
doc['buffers']=[dict(byteLength=len(data),uri='collection.bin')]
(out/'collection.gltf').write_text(json.dumps(doc,indent=2))
(out/'collection.bin').write_bytes(data)
# Recording sampled coordinates also lets the local preview use the precise same geometry.
with (out/'preview-frames.txt').open('w') as f:
    for frame in range(samples):
        for i,(name,w,h) in enumerate(sizes):
            x,y,z=position(i,frame/samples)
            k=44.786/(44.786-z)
            xx,yy=200+10*k*x,120-10*k*(y-1)
            assert xx-5*k*w>=50 and xx+5*k*w<=350 and yy-5*k*h>=30 and yy+5*k*h<=210
            print(name,xx,yy,z,k*w*10,k*h*10,file=f)
