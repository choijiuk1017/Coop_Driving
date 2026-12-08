import bpy, math, json, os
from mathutils import Matrix, Vector
base=os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.open_mainfile(filepath=base+'/Truck_Rigged.blend')
rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
truck=next(o for o in bpy.data.objects if o.type=='MESH')
right={'Phys_Wheel_FR','Phys_Wheel_BR'}
def bones():
 return {b.name:{'matrix':[list(r) for r in b.matrix_local],'parent':b.parent.name if b.parent else None} for b in rig.data.bones}
before_bones=bones()
before=[v.co.copy() for v in truck.data.vertices]
weights=[[(g.group,g.weight) for g in v.groups] for v in truck.data.vertices]
uv_before=[[tuple(d.uv) for d in layer.data] for layer in truck.data.uv_layers]
materials=[p.material_index for p in truck.data.polygons]
changed={}
for name in sorted(right):
 group=truck.vertex_groups[name]
 indices=[v.index for v in truck.data.vertices if any(g.group==group.index and g.weight>0.999 for g in v.groups)]
 assert len(indices)>0
 center=truck.matrix_world.inverted() @ rig.matrix_world @ rig.data.bones[name].head_local
 rotation=Matrix.Translation(center) @ Matrix.Rotation(math.pi,4,'Z') @ Matrix.Translation(-center)
 for i in indices:truck.data.vertices[i].co=rotation @ before[i]
 # Explicitly rebind rigid wheel vertices to the same, unchanged bone.
 group.add(indices,1.0,'REPLACE')
 changed[name]={'vertices':len(indices),'pivot':list(center),'rotation_degrees':180,'axis':'Z'}
truck.data.update();bpy.context.view_layer.update()
assert bones()==before_bones
assert [[(g.group,g.weight) for g in v.groups] for v in truck.data.vertices]==weights
assert [[tuple(d.uv) for d in layer.data] for layer in truck.data.uv_layers]==uv_before
assert [p.material_index for p in truck.data.polygons]==materials
for v in truck.data.vertices:
 name=truck.vertex_groups[v.groups[0].group].name
 if name not in right:assert (v.co-before[v.index]).length<1e-7
# Exercise each wheel independently; restore every pose transform after testing.
def evaluated():
 ev=truck.evaluated_get(bpy.context.evaluated_depsgraph_get());m=ev.to_mesh()
 result=[v.co.copy() for v in m.vertices];ev.to_mesh_clear();return result
rest=evaluated()
for name in right:
 pb=rig.pose.bones[name];original=pb.matrix_basis.copy()
 pb.matrix_basis=original @ Matrix.Rotation(.4,4,'Y');bpy.context.view_layer.update();posed=evaluated()
 selected=[v.index for v in truck.data.vertices if truck.vertex_groups[v.groups[0].group].name==name]
 others=[v.index for v in truck.data.vertices if truck.vertex_groups[v.groups[0].group].name!=name]
 assert max((posed[i]-rest[i]).length for i in selected)>.01
 assert max((posed[i]-rest[i]).length for i in others)<1e-5
 pb.matrix_basis=original;bpy.context.view_layer.update()
bpy.ops.object.select_all(action='DESELECT');truck.select_set(True);rig.select_set(True);bpy.context.view_layer.objects.active=rig
bpy.ops.export_scene.fbx(filepath=base+'/SKM_Truck_WheelFixed.fbx',use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='Y',axis_up='Z',use_mesh_modifiers=True,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',primary_bone_axis='Y',secondary_bone_axis='X')
bpy.ops.wm.save_as_mainfile(filepath=base+'/Truck_WheelFixed.blend')
report={'modified':changed,'bones_unchanged':True,'weights_unchanged':True,'uvs_materials_unchanged':True,'other_vertices_unchanged':True,'independent_wheel_animation_passed':True}
open(base+'/wheel_fix_validation.json','w').write(json.dumps(report,indent=2))
# Render the repaired right side for inspection (camera only, no model changes).
scene=bpy.context.scene;cam=scene.camera
cam.location=(4.2,-5,2.3);cam.rotation_euler=(Vector((0,0,.6))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.render.filepath=base+'/Truck_WheelFixed_Right.png';bpy.ops.render.render(write_still=True)
print(json.dumps(report))
