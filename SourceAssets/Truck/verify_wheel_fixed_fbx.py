import bpy,json,os
from mathutils import Vector
out=os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.open_mainfile(filepath=out+'/Truck_WheelFixed.blend')
mesh=bpy.data.objects['SKM_Truck'];rig=bpy.data.objects['Armature']
expected={b.name:(b.parent.name if b.parent else None,rig.matrix_world@b.head_local) for b in rig.data.bones}
positions=[mesh.matrix_world@v.co for v in mesh.data.vertices]
uv_count=len(mesh.data.uv_layers);poly_count=len(mesh.data.polygons)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=out+'/SKM_Truck_WheelFixed.fbx',ignore_leaf_bones=False)
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
assert len(mesh.data.vertices)==len(positions)
assert len(mesh.data.polygons)==poly_count
assert len(mesh.data.uv_layers)==uv_count
assert set(b.name for b in rig.data.bones)==set(expected)
for b in rig.data.bones:
 parent,pos=expected[b.name]
 assert (b.parent.name if b.parent else None)==parent
 assert (rig.matrix_world@b.head_local-pos).length<1e-4,(b.name,rig.matrix_world@b.head_local,pos)
error=max((mesh.matrix_world@v.co-positions[v.index]).length for v in mesh.data.vertices)
assert error<1e-4,error
assert all(len(v.groups)==1 and abs(v.groups[0].weight-1)<1e-5 for v in mesh.data.vertices)
report=json.load(open(out+'/wheel_fix_validation.json'))
report['fbx_roundtrip']={'passed':True,'max_vertex_error_m':error,'uv_layers':uv_count,'bone_hierarchy':'exact match to blend','weights':'all vertices rigidly weighted'}
open(out+'/wheel_fix_validation.json','w').write(json.dumps(report,indent=2))
print('ROUNDTRIP_PASS',report['fbx_roundtrip'])

