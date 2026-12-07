import bpy,math,json,os
from mathutils import Matrix,Vector
out=os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(out,'Source','Truck_binary.fbx'))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
source_count=sum(len(o.data.vertices) for o in meshes)
centers={o.name:o.matrix_world.translation.copy() for o in meshes if o.name in ['Cylinder013','Cylinder026','Cylinder027','Cylinder028']}
ycenter=(centers['Cylinder013'].y+centers['Cylinder027'].y)/2
floor=min((o.matrix_world@v.co).z for o in meshes for v in o.data.vertices)
rotate=Matrix.Rotation(math.pi/2,4,'Z')
xf=Matrix.Translation((ycenter,0,-floor))@rotate
wheel_names={'Cylinder013':'Phys_Wheel_FL','Cylinder026':'Phys_Wheel_FR','Cylinder027':'Phys_Wheel_BL','Cylinder028':'Phys_Wheel_BR'}
targets={wheel_names[k]:xf@v for k,v in centers.items()}
# Bake transform into geometry, preserving UVs and material assignments.
for o in meshes:
 mat=xf@o.matrix_world
 o.parent=None;o.matrix_world=Matrix.Identity(4)
 o.data.transform(mat)
 if mat.determinant()<0:o.data.flip_normals()
 o.data.update()
 o['source_object']=o.name
 o['rig_bone']=wheel_names.get(o.name,'Root')
originals=set(bpy.context.scene.objects)
bpy.ops.import_scene.fbx(filepath=os.path.join(out,'Source','SKM_SportsCar_original.fbx'),ignore_leaf_bones=False)
imported=set(bpy.context.scene.objects)-originals
rig=next(o for o in imported if o.type=='ARMATURE')
world=rig.matrix_world.copy();rig.parent=None;rig.matrix_world=Matrix.Identity(4);rig.data.transform(world)
for o in imported:
 if o!=rig:bpy.data.objects.remove(o,do_unlink=True)
rig.name='Armature';rig.data.name='Truck_SportsCar_Skeleton'
bpy.context.view_layer.objects.active=rig
rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
bones=rig.data.edit_bones
old={b.name:(b.head.copy(),b.tail.copy(),b.parent.name if b.parent else 'Root',b.roll) for b in bones}
front=targets['Phys_Wheel_FL'];rear=targets['Phys_Wheel_BL']
sx=(front.x-rear.x)/(1.35+1.292);sy=front.y/.9
for b in bones:
 h,t,p,r=old[b.name]
 blend=(h.x+1.292)/(1.35+1.292)
 zbase=.265+blend*(.25-.265)
 b.head=(rear.x+(h.x+1.292)*sx,h.y*sy,front.z+(h.z-zbase)*sy)
 b.tail=b.head+(t-h)*sy
 b.roll=r
root=bones.new('Root');root.head=(0,0,0);root.tail=(0,.3,0)
for b in bones:
 if b!=root and b.parent is None:b.parent=root
bpy.ops.object.mode_set(mode='OBJECT')
# Explicit rigid weights avoid automatic-weight deformation of vehicle panels.
for o in meshes:
 group=o.vertex_groups.new(name=o['rig_bone']);group.add(list(range(len(o.data.vertices))),1.0,'REPLACE')
 o.parent=rig;o.matrix_parent_inverse=rig.matrix_world.inverted()
 mod=o.modifiers.new('Vehicle Skeleton','ARMATURE');mod.object=rig
rig.show_in_front=True
bpy.context.view_layer.update()
# Validate rest pose, weights and independent wheel motion before exporting.
assert sum(len(o.data.vertices) for o in meshes)==source_count
for o in meshes:
 assert all(len(v.groups)==1 and abs(v.groups[0].weight-1)<1e-6 for v in o.data.vertices)
for name,target in targets.items():assert (rig.matrix_world@rig.data.bones[name].head_local-target).length<1e-5
for name,(_,_,parent,_) in old.items():assert rig.data.bones[name].parent.name==parent
bpy.ops.object.select_all(action='DESELECT')
for o in meshes:o.select_set(True)
# Join preserves rigid groups/materials/UVs; one skeletal mesh for Unreal.
bpy.context.view_layer.objects.active=meshes[0]
bpy.ops.object.join();truck=bpy.context.object;truck.name='SKM_Truck'
bpy.context.view_layer.update()
dg=bpy.context.evaluated_depsgraph_get()
def evaluated():
 ev=truck.evaluated_get(dg);m=ev.to_mesh();p=[ev.matrix_world@v.co for v in m.vertices];ev.to_mesh_clear();return p
rest=evaluated()
for name in targets:
 pb=rig.pose.bones[name];pb.rotation_mode='XYZ';pb.rotation_euler.y=.4
 bpy.context.view_layer.update();posed=evaluated()
 affected=[v.index for v in truck.data.vertices if truck.vertex_groups[v.groups[0].group].name==name]
 other=[v.index for v in truck.data.vertices if truck.vertex_groups[v.groups[0].group].name!=name]
 assert max((posed[i]-rest[i]).length for i in affected)>.01
 assert max((posed[i]-rest[i]).length for i in other)<1e-5
 pb.rotation_euler=(0,0,0);bpy.context.view_layer.update()
# Keep editable source in meters; export with the original vehicle's +X forward, +Z up axes.
bpy.ops.object.select_all(action='DESELECT');truck.select_set(True);rig.select_set(True)
bpy.context.view_layer.objects.active=rig
bpy.ops.export_scene.fbx(filepath=out+'/SKM_Truck_Rigged.fbx',use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,axis_forward='Y',axis_up='Z',use_mesh_modifiers=True,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',primary_bone_axis='Y',secondary_bone_axis='X')
report={'vertices':source_count,'polygons':len(truck.data.polygons),'bones':len(rig.data.bones),'materials':[m.name for m in truck.data.materials],'wheel_centers_cm':{k:[round(x*100,4) for x in v] for k,v in targets.items()},'wheel_radius_cm':round(.6095425486564636*50,4),'wheel_width_cm':round(.24275065958499908*100,4),'validation':'All vertices weighted rigidly; hierarchy preserved below Root; wheel rotation affects only its own wheel.'}
open(out+'/rig_validation.json','w').write(json.dumps(report,indent=2))
# Preview camera and workbench render (not included in FBX).
bpy.ops.object.camera_add(location=(4.8,5,3.5));cam=bpy.context.object
cam.rotation_euler=(Vector((0,0,.6))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=4.3
scene=bpy.context.scene;scene.camera=cam;scene.world=bpy.data.worlds.new("PreviewWorld")
scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='MATERIAL';scene.display.shading.show_shadows=True;scene.display.shading.show_cavity=True;scene.display.shading.background_type='WORLD';scene.world.color=(.08,.08,.08)
scene.render.resolution_x=1000;scene.render.resolution_y=800;scene.render.resolution_percentage=100
# Open the blend with the rig selected and model comfortably framed.
bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);bpy.context.view_layer.objects.active=rig
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   area.spaces.active.region_3d.view_distance=5
   area.spaces.active.region_3d.view_location=(0,0,.6)
bpy.ops.wm.save_as_mainfile(filepath=out+'/Truck_Rigged.blend')
scene.render.filepath=out+'/Truck_Rigged_Preview.png';bpy.ops.render.render(write_still=True)
print('VALIDATION',json.dumps(report))




