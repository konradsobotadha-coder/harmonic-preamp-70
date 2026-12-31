# SPDX-License-Identifier: AGPL-3.0-or-later
"""Original orthographic knob assets. Run: blender -b -t 4 --python assets/render_knobs.py.
Indicators are drawn by the editor at the actual parameter angle."""
import bpy, math, os
from mathutils import Vector
from pathlib import Path
out=Path(__file__).resolve().parent
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=96
scene.cycles.use_denoising=False
scene.render.resolution_x=scene.render.resolution_y=320
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.render.image_settings.color_depth='8'
scene.render.film_transparent=True
scene.world.color=(.20,.20,.20)
scene.view_settings.view_transform='AgX'
bpy.ops.object.camera_add(location=(0,0,6))
cam=bpy.context.object
cam.data.type='ORTHO';cam.data.ortho_scale=2.36
cam.rotation_euler=(0,0,0);scene.camera=cam
def light(name,xyz,power,size,colour,shape='DISK',size_y=None):
    data=bpy.data.lights.new(name,'AREA');data.energy=power;data.shape=shape;data.size=size;data.color=colour
    if size_y is not None:data.size_y=size_y
    ob=bpy.data.objects.new(name,data);scene.collection.objects.link(ob);ob.location=xyz
    ob.rotation_euler=(-ob.location).to_track_quat('-Z','Y').to_euler()
light('Broad softbox',(-3,4,5),550,4,(1,.93,.84),'RECTANGLE',2.4)
light('Rim',(3,0,3),200,2.4,(.83,.91,1),'RECTANGLE',.7)
light('Fill',(-2,-3,3),90,3,(1,.97,.94))
def mat(name,rgb,metal,rough,coat=0):
    m=bpy.data.materials.new(name);m.use_nodes=True
    nd=m.node_tree.nodes;lk=m.node_tree.links;bs=nd.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*rgb,1)
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=rough
    bs.inputs['Coat Weight'].default_value=coat
    bs.inputs['Coat Roughness'].default_value=.22
    n=nd.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=145;n.inputs['Detail'].default_value=2
    bump=nd.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.10;bump.inputs['Distance'].default_value=.008
    lk.new(n.outputs['Fac'],bump.inputs['Height']);lk.new(bump.outputs['Normal'],bs.inputs['Normal'])
    return m
black=mat('Black phenolic resin',(.012,.012,.011),0,.29,.26)
burgundy=mat('Ox-blood phenolic resin',(.20,.012,.015),0,.26,.34)
rim=mat('Black mounting skirt',(.012,.013,.013),.25,.4)
silver=mat('Turned aluminium',(.52,.49,.43),.93,.27,.12)
def body(name,rings,material,lobes=10):
    # rings: (radius,z,scallop depth). This original lathe geometry has a
    # softly curved dome and repeated finger-grip scallops, not a copied mesh.
    N=192;verts=[];faces=[]
    for rad,z,depth in rings:
        for i in range(N):
            t=math.tau*i/N;r=rad*(1-depth*(.5+.5*math.cos(lobes*t)))
            verts.append((r*math.cos(t),r*math.sin(t),z))
    for j in range(len(rings)-1):
        for i in range(N):
            n=(i+1)%N;faces.append((j*N+i,j*N+n,(j+1)*N+n,(j+1)*N+i))
    faces.append(tuple(reversed(range(N))));faces.append(tuple(range((len(rings)-1)*N,len(rings)*N)))
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
    ob=bpy.data.objects.new(name,mesh);scene.collection.objects.link(ob);ob.data.materials.append(material)
    for p in mesh.polygons:p.use_smooth=len(p.vertices)==4
    return ob
def clear_models():
    for ob in list(scene.objects):
        if ob.type=='MESH':bpy.data.objects.remove(ob,do_unlink=True)
def render(name,material,cap=False,lobes=10):
    clear_models()
    body('Seat',[(.88,.0,0),(.97,.03,0),(1,.07,0),(.98,.11,0),(.94,.14,0)],rim)
    body('Gripped knob',[(.90,.12,.08),(.98,.17,.08),(1,.25,.07),(.97,.37,.075),(.93,.43,.075),(.87,.48,.06),(.79,.52,.025),(.66,.55,0),(.47,.57,0),(.24,.582,0),(.02,.586,0)],material,lobes)
    if cap:
        body('Machined cap',[(.62,.55,0),(.66,.57,0),(.65,.60,0),(.60,.628,0),(.42,.632,0),(.01,.633,0)],silver)
    scene.render.filepath=str(out/(name+'.png'));bpy.ops.render.render(write_still=True)
render('output_knob',black)
render('red_knob',burgundy)
render('silver_knob',black,True,16)
