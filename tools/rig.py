"""Model format conversion. The original artwork is prepared by the native asset tool."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path('deps/pycgfx-HEAD').resolve()))
import main as pack
import gltflib
from cgfx.sobj import BillboardMode,SkeletonFlag
from cgfx.shared import ColorFloat
from cgfx.mtob import DepthFlag,BlendFunction
path=Path('art/banner/collection.gltf')
gltf=gltflib.GLTF.load(str(path),load_file_resources=True)
cgfx=pack.convert_gltf(gltf)
model=cgfx.data.models['COMMON']
model.skeleton.flags |= SkeletonFlag.IsTranslateAnimationEnabled
for name in ['Logo','Sam','Freddi','Fox','Putt']:
    bone=model.skeleton.bones[name]
    bone.billboard_mode=BillboardMode.Screen
    material=model.materials[name+'Mat']
    # Blend antialiased edge pixels. Discard transparent fragments before
    # writing depth so front-facing cards never mask the whole rear card.
    material.material_color.constant[0]=ColorFloat(0,0,0,1)
    material.fragment_shader.alpha_test.enabled=True
    material.fragment_shader.alpha_test.cutoff=12
    ops=material.fragment_operations
    ops.depth_operation.flags=DepthFlag.TestEnabled|DepthFlag.MaskEnabled
    ops.blend_operation.src_alpha=BlendFunction.One
    assert ops.blend_operation.src_color==BlendFunction.SrcAlpha
    assert ops.blend_operation.dst_color==BlendFunction.InvSrcAlpha
    tex=cgfx.data.textures[name]
    assert tex.width<=256 and tex.height<=256
    payload=(path.parent/(name+'.rgba4')).read_bytes()
    assert len(payload)==len(tex.pixel_based_image.data)==tex.width*tex.height*2
    tex.pixel_based_image.data=payload
anim=cgfx.data.skeletal_animations['COMMON']
assert anim.frame_size==720 and anim.looping
assert set(anim.member_animations_data)=={'Freddi','Fox','Putt','Sam'}
for n in anim.member_animations_data:
    a=anim.member_animations_data[n]
    for channel in [a.pos_x,a.pos_y,a.pos_z]:
        assert channel.start_frame==0 and channel.end_frame==720
result=pack.write(cgfx)
assert len(result)<=0x80000
path.with_suffix('.cgfx').write_bytes(result)
