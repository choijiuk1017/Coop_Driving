import re,sys,os
sys.path.insert(0,r'C:\Program Files\Blender Foundation\Blender 4.5\4.5\scripts\addons_core')
from io_scene_fbx import encode_bin, data_types
from array import array
s=open(sys.argv[-2],encoding='utf-8-sig').read()
tokens=re.findall(r'"[^"\n]*"|;[^\n]*|\n|[^\s,:{}*]+|[:,{}*]',s)
tokens=[t for t in tokens if not t.startswith(';')]
i=0
float_arrays={'Vertices','Normals','NormalsW','Tangents','TangentsW','Binormals','BinormalsW','UV','Colors','Weights','Transform','TransformLink','TransformAssociateModel','KeyValueFloat','KeyAttrDataFloat','Matrices'}
long_arrays={'KeyTime'}
def parse(parent):
 global i
 while i<len(tokens):
  if tokens[i]=='\n':i+=1;continue
  if tokens[i]=='}':i+=1;return
  name=tokens[i];i+=1
  assert tokens[i]==':',(name,tokens[i]);i+=1
  e=encode_bin.FBXElem(name.encode());parent.elems.append(e)
  if tokens[i]=='*':
   i+=1;count=int(tokens[i]);i+=1
   while tokens[i]!='a':i+=1
   i+=2;vals=[]
   while tokens[i]!='}':
    if tokens[i] not in (',','\n'): vals.append(tokens[i])
    i+=1
   i+=1
   assert len(vals)==count,(name,len(vals),count)
   if name in float_arrays:e.add_float64_array(array('d',map(float,vals)))
   elif name in long_arrays:e.add_int64_array(array(data_types.ARRAY_INT64,map(int,vals)))
   else:e.add_int32_array(array(data_types.ARRAY_INT32,map(int,vals)))
   continue
  vals=[]
  while i<len(tokens) and tokens[i] not in ('\n','{','}'):
   if tokens[i]!=',':vals.append(tokens[i])
   i+=1
  for n,v in enumerate(vals):
   if v.startswith('"'):
    v=v[1:-1]
    if '::' in v and name in {'Model','Geometry','Material','Texture','Video','NodeAttribute','Deformer','Pose','AnimationStack','AnimationLayer','AnimationCurveNode','AnimationCurve','Document'}:
     typ,nm=v.split('::',1);v=nm+'\x00\x01'+typ
    e.add_string(v.encode())
   elif name=='P' and n>=4 and vals[1].strip(chr(34)) in ('double','Number','Vector3D','Vector','Color','ColorRGB','Lcl Translation','Lcl Rotation','Lcl Scaling','Visibility'):e.add_float64(float(v))
   elif v in ('T','F','Y','N'):e.add_bool(v in ('T','Y'))
   elif any(c in v for c in '.eE'):e.add_float64(float(v))
   elif name=='C' or (n==0 and name in {'Model','Geometry','Material','Texture','Video','NodeAttribute','Deformer','Pose','AnimationStack','AnimationLayer','AnimationCurveNode','AnimationCurve','Document','RootNode','Node'}):e.add_int64(int(v))
   elif abs(int(v))>2147483647:e.add_int64(int(v))
   else:e.add_int32(int(v))
  if i<len(tokens) and tokens[i]=='{':i+=1;parse(e)
root=encode_bin.FBXElem(b'');parse(root)
encode_bin.write(sys.argv[-1],root,7400)
print('CONVERTED',sys.argv[-1])



