# BRUMMBAER, das ganze Fenster als 3D-Modell (Blender): python3 scene.py BREITE PROBEN ZIEL.png dark|lit|slider; 'places' schreibt nur ../../src/Places.h
import bpy, math, sys, random
from shape import rounded
random.seed(3)
W=int(sys.argv[1]); SPP=int(sys.argv[2]); OUT=sys.argv[3]; PASS=sys.argv[4]   # dark, lit, slider, places
HERE=__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/'
BODY=[(-2.3,.50,.25),(-4.15,1.62,.05),(-3.15,2.02,.7),(-.7,1.22,1.7),(2.2,1.95,.9),(4.05,1.18,.10),(3.42,-.35,.8),(3.98,-1.98,.08),(2.3,-2.42,.9),(.3,-1.66,1.5),(-1.45,-2.02,.7),(-3.0,-1.52,.05),(-1.85,-.80,.5),(-2.0,-.50,.12)]
CUTS=[[(1.35,1.36,.06),(2.35,1.66,.35),(3.45,1.12,.07),(3.0,.62,.25)],[(2.02,-1.76,.05),(2.46,-2.05,.22),(3.50,-1.80,.06),(3.36,-1.49,.12)]]
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene; C=S.collection
def mat(n,col,met=0,ro=.4,em=0,coat=0,noise=0,bump=0,scale=60,stretch=None):
    m=bpy.data.materials.new(n);m.use_nodes=True;N=m.node_tree;b=N.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=(*col,1);b.inputs['Metallic'].default_value=met;b.inputs['Roughness'].default_value=ro
    b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=.06
    if em: b.inputs['Emission Color'].default_value=(*col,1);b.inputs['Emission Strength'].default_value=em
    if noise or bump:
        tc=N.nodes.new('ShaderNodeTexCoord');mp=N.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=stretch or (1,1,1)
        t=N.nodes.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=scale;t.inputs['Detail'].default_value=8
        N.links.new(tc.outputs['Object'],mp.inputs[0]);N.links.new(mp.outputs[0],t.inputs['Vector'])
        r=N.nodes.new('ShaderNodeMapRange');r.inputs['To Min'].default_value=max(.03,ro-noise);r.inputs['To Max'].default_value=ro+noise;r.inputs['From Min'].default_value=.3;r.inputs['From Max'].default_value=.7
        N.links.new(t.outputs[0],r.inputs[0]);N.links.new(r.outputs[0],b.inputs['Roughness'])
        if bump:
            u=N.nodes.new('ShaderNodeBump');u.inputs['Strength'].default_value=bump;u.inputs['Distance'].default_value=.02;N.links.new(t.outputs[0],u.inputs['Height']);N.links.new(u.outputs[0],b.inputs['Normal'])
    return m
paint=mat('lack',(.014,.060,.078),.72,.30,coat=1,noise=.07,bump=.05,scale=420)
black=mat('schwarz',(.012,.012,.014),0,.40,noise=.07,scale=9)
steel=mat('stahl',(.50,.49,.47),1,.26,noise=.06,scale=8)
dark=mat('dunkelstahl',(.09,.09,.10),1,.36,noise=.07,scale=7)
wood=mat('holz',(.030,.017,.012),0,.46,noise=.12,bump=.25,scale=9,stretch=(1,14,1))
felt=mat('filz',(.55,.10,.015),0,.95,bump=1,scale=60)
glow=mat('glut',(1,.13,.012),0,.5,em=1.35); cyan=mat('cyan',(.05,.75,1),0,.5,em=7)
wall=mat('innen',(.75,.09,.02),0,.25,coat=.6)
floor=mat('boden',(.012,.013,.016),.2,.36,noise=.10,bump=.10,scale=1.3)
pearl=mat('perl',(.55,.62,.62),.2,.2,coat=1,noise=.1,scale=12); white=mat('druck',(.62,.60,.54),0,.6)
def add(o,m): 
    C.objects.link(o) if o.name not in C.objects else 0; o.data.materials.append(m); return o
def plate(paths,z,h,bev,m,res=0,off=None):
    c=bpy.data.curves.new('p','CURVE');c.dimensions='2D';c.fill_mode='BOTH';c.extrude=max(.001,h/2-bev);c.bevel_depth=bev;c.bevel_resolution=res;c.offset=-bev if off is None else off
    for P in paths:
        s=c.splines.new('POLY');s.points.add(len(P)-1);s.use_cyclic_u=True
        for q,p in zip(s.points,P):q.co=(p[0],p[1],0,1)
    o=bpy.data.objects.new('p',c);o.location.z=z+h/2;return add(o,m)
def rect(x,y,w,h,r=.03): return rounded([(x-w/2,y-h/2,r),(x-w/2,y+h/2,r),(x+w/2,y+h/2,r),(x+w/2,y-h/2,r)],6)
def cyl(x,y,z,r,h,m,rot=None,v=64,bev=0):
    bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=h,location=(x,y,z),vertices=v,rotation=rot or (0,0,0));o=bpy.context.object;o.data.materials.append(m)
    for p in o.data.polygons:p.use_smooth=len(p.vertices)==4
    if bev: b=o.modifiers.new('b','BEVEL');b.width=bev;b.segments=4;b.limit_method='ANGLE';o.data.set_sharp_from_angle(angle=.7)
    return o
def text(s,x,y,z,size,m=white,rot=0):
    c=bpy.data.curves.new(s,'FONT');c.body=s;c.size=size;c.align_x='CENTER';c.align_y='CENTER';c.extrude=.001;c.space_character=1.15
    c.font=FONT; o=bpy.data.objects.new(s,c);o.scale.x=-1;o.location=(x,y,z);o.rotation_euler.z=rot;return add(o,m)
FONT=bpy.data.fonts.load(HERE+'Barlow-Bold.ttf')
body=rounded(BODY); cuts=[rounded(c) for c in CUTS]; TOP=.55
from shapely.geometry import Polygon
chrome=mat('rand',(.30,.30,.31),1,.24,noise=.06,scale=6); brass=mat('messing',(.50,.30,.11),1,.30,noise=.08,scale=9)
plate([body]+[c[::-1] for c in cuts],0,.47,.09,chrome,3)
P=Polygon(body).buffer(-.055)
for c in cuts: P=P.difference(Polygon(c).buffer(.05))
P=P.simplify(.002); plate([list(P.exterior.coords)[:-1]]+[list(h.coords)[:-1] for h in P.interiors],.38,TOP-.38,.05,paint,4)
tube=mat('roehre',(1,.17,.02),0,.4,em=7 if PASS=='lit' else 1.1); back=mat('ruecken',(.10,.03,.012),.6,.45)
for c in cuts:                      # lackierte Innenkante und Glut darunter
    cc=bpy.data.curves.new('w','CURVE');cc.dimensions='3D';cc.extrude=.2;s=cc.splines.new('POLY');s.points.add(len(c)-1);s.use_cyclic_u=True
    for q,p in zip(s.points,c):q.co=(p[0],p[1],.24,1)
    add(bpy.data.objects.new('w',cc),wall)
    cx=sum(p[0] for p in c)/len(c);cy=sum(p[1] for p in c)/len(c)
    plate([[(cx+(p[0]-cx)*.93,cy+(p[1]-cy)*.93) for p in c]],-.34,.02,.001,back)
    from shapely.geometry import LineString
    y0,y1=min(p[1] for p in c),max(p[1] for p in c)
    for t in(.25,.5,.75):
        yy=y0+(y1-y0)*t; ln=LineString([(-9,yy),(9,yy)]).intersection(Polygon(c).buffer(-.10))
        if ln.length>.2: A,B=ln.coords[0],ln.coords[-1]; cyl((A[0]+B[0])/2,yy,-.20,.028,ln.length,tube,(0,math.pi/2,0),16)
    ys=[p[1] for p in c];xs=[p[0] for p in c]      # Lamellen wie eine Jalousie, dahinter die Glut
    for i in range(1,9):
        yy=min(ys)+(max(ys)-min(ys))*i/9; X=[]
        for a,b in zip(c,c[1:]+c[:1]):
            if (a[1]-yy)*(b[1]-yy)<0: X.append(a[0]+(b[0]-a[0])*(yy-a[1])/(b[1]-a[1]))
        if len(X)>1: 
            o=plate([rect(0,0,max(X)-min(X)-.02,.062,.01)],0,.014,.004,dark);o.location=((max(X)+min(X))/2,yy,.20);o.rotation_euler.x=.75
# Hals
NX=-1.15; plate([[(-9,-.36),(NX,-.44),(NX+.07,0),(NX,.44),(-9,.36)]],TOP-.06,.24,.03,wood,3); FZ=TOP+.18
BR=2.25; SL=9.6  # Steg, Mensur
def fx(n): return BR-SL*2**(-n/12)
for n in range(3,22):
    x=fx(n); 
    if x<NX-.04: cyl(x,0,FZ+.005,.022,.80+.012*n/2,steel,(math.pi/2,0,0),16)
    if n in(5,7,9,12,15,17,19,21) and (fx(n)+fx(n-1))/2<NX-.05:
        xm=(fx(n)+fx(n-1))/2; w=(fx(n)-fx(n-1))*.30
        for k in ((-.2,.2) if n==12 else (0,)): plate([[(xm-w,k-.05),(xm+w*.5,k-.05),(xm+w,k+.05),(xm-w*.5,k+.05)]],FZ-.008,.010,.001,pearl)
SY=[.285,.095,-.095,-.285]; SZ=FZ+.10
# Tonabnehmer
for x,sl in((-.55,.0),(.62,.0)):
    plate([rect(x,0,.56,1.16,.09)],TOP-.02,.17,.035,black,3)
    plate([rect(x,0,.035,.92,.017)],TOP+.145,.012,.003,cyan if PASS=='lit' else mat('aus%d'%(x*10),(.03,.10,.12),0,.35))
    for y in(-.5,.5): cyl(x+.19,y,TOP+.152,.035,.02,steel,bev=.006)
    for y in SY:
        for dx in(-.13,.13): cyl(x+dx,y,TOP+.155,.042,.025,dark,bev=.008)
# Daempfer: Messingschlitten auf zwei Wellen, Kolben mit Filz
DX=1.42
plate([rect(DX,0,.50,1.46,.05)],TOP-.02,.05,.015,dark,2)
for dx in(-.17,.17): cyl(DX+dx,0,TOP+.075,.027,1.40,steel,(math.pi/2,0,0),24)
for y in(-.60,.60):
    plate([rect(DX,y,.46,.16,.04)],TOP+.02,.13,.025,brass,3)
    for dx in(-.17,.17): cyl(DX+dx,y,TOP+.153,.030,.02,steel,v=6,bev=.004)
plate([rect(DX,0,.27,1.02,.05)],TOP+.04,.07,.02,dark,3)
for y in SY: plate([rect(DX,y,.17,.155,.03)],TOP+.08,SZ-TOP-.095,.02,felt,2)
plate([rect(DX,-.98,.10,.62,.06)],TOP-.005,.03,.01,black,2); SL_=[plate([rect(DX,-.98,.24,.13,.04)],TOP+.03,.14,.035,brass,3),plate([rect(DX,-.98,.16,.022,.01)],TOP+.168,.006,.002,cyan)]
# Steg
plate([rect(BR+.18,0,.82,1.22,.06)],TOP-.01,.09,.03,dark,2)
for y in SY:
    plate([rect(BR+.02,y,.34,.165,.03)],TOP+.08,SZ-TOP-.10,.03,steel,3); cyl(BR+.36,y,TOP+.14,.03,.46,steel,(0,math.pi/2,0),20); cyl(BR+.55,y,SZ-.09,.062,.07,steel,(0,math.pi/2,0),24)
# Saiten, umsponnen
def wound(n,r):
    m=mat('saite%d'%n,(.56,.52,.46),1,.27);N=m.node_tree;tc=N.nodes.new('ShaderNodeTexCoord');w=N.nodes.new('ShaderNodeTexWave');w.bands_direction='Z';w.inputs['Scale'].default_value=16;u=N.nodes.new('ShaderNodeBump');u.inputs['Strength'].default_value=.35;u.inputs['Distance'].default_value=.012
    N.links.new(tc.outputs['Object'],w.inputs['Vector']);N.links.new(w.outputs['Fac'],u.inputs['Height']);N.links.new(u.outputs[0],N.nodes['Principled BSDF'].inputs['Normal']);return m
for i,(y,r) in enumerate(zip(SY,(.036,.030,.024,.018))):
    a=(-9,y*.80,SZ-.03);b=(BR+.55,y,SZ); L=math.dist(a,b); cyl((a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2,r,L,wound(i,r),(0,math.pi/2,math.atan2(b[1]-a[1],b[0]-a[0])),20)
# Regler
def regler(x,y,r,l):
    cyl(x,y,TOP+.02,r*1.22,.03,dark,bev=.01); k=cyl(x,y,TOP+.15,r,.26,black,v=48,bev=.03)
    for j in range(24):
        a=j*math.tau/24+random.uniform(-.01,.01); cyl(x+r*math.cos(a),y+r*math.sin(a),TOP+.13,.012,.18,black,v=10)
    cyl(x,y,TOP+.284,r*.74,.012,steel,bev=.004)
    text(l,x,y+(r+.13),TOP+.003,.088)
for q in((-1.22,-1.10,.18,'MODE'),(-.40,-1.10,.17,'PICKUP'),(2.10,-1.10,.17,'TONE'),(2.86,-1.10,.17,'VOLUME')): regler(*q)
text('MUTE',DX,-1.41,TOP+.003,.088)
# der Sticker auf dem langen Horn (sticker.png aus sticker.py): Vinyl, eine Ecke steht ab, zwei kleine Blasen
def sticker(cx,cy,w,deg):
    h=w*548/1800; t=math.radians(deg); nx,ny=300,100; V=[];F=[];U=[]
    for j in range(ny+1):
        for i in range(nx+1):
            u,v=i/nx,j/ny; X=(u-.5)*w; Y=(v-.5)*h; c=max(0,(u-.90)/.10+(v-.62)/.38-.75); z=TOP+.006+.15*c*c
            for bu,bv,br in((.36,.80,.030),(.63,.20,.022)): q=math.hypot(u-bu,(v-bv)*.30)/br; z+=.007*math.exp(-q*q*2)
            wx,wy=cx-X*math.cos(t)+Y*math.sin(t),cy+X*math.sin(t)+Y*math.cos(t); ax,ay=abs(wx+.55)-.19,abs(wy)-.49; e=math.hypot(max(ax,0),max(ay,0))+min(max(ax,ay),0)-.09      # vor dem Tonabnehmer wirft er eine kleine Welle
            z+=.013*math.exp(-((e-.040)/.018)**2)*(.65+.35*math.sin(31*wx+23*wy))
            V.append((cx-X*math.cos(t)+Y*math.sin(t),cy+X*math.sin(t)+Y*math.cos(t),z)); U.append((u,v))
    for j in range(ny):
        for i in range(nx): k=j*(nx+1)+i; F.append((k,k+nx+1,k+nx+2,k+1))
    g=bpy.data.meshes.new('sticker'); g.from_pydata(V,[],F); l=g.uv_layers.new()
    for p in g.polygons:
        p.use_smooth=True
        for q in p.loop_indices: l.data[q].uv=U[g.loops[q].vertex_index]
    m=mat('vinyl',(1,1,1),0,.38,coat=.35,noise=.10,scale=7); N=m.node_tree; b=N.nodes['Principled BSDF']; im=N.nodes.new('ShaderNodeTexImage'); im.image=bpy.data.images.load(HERE+'sticker.png'); im.extension='CLIP'
    dim=N.nodes.new('ShaderNodeGamma'); dim.inputs[1].default_value=1.45; N.links.new(im.outputs[0],dim.inputs[0]); N.links.new(dim.outputs[0],b.inputs['Base Color']); N.links.new(im.outputs[1],b.inputs['Alpha'])
    add(bpy.data.objects.new('sticker',g),m)
sticker(-1.80,1.09,2.35,19.5)
for i,q in enumerate(('OFF','LIGHT','HEAVY')): text(q,DX-.30,-.78-.2*i,TOP+.003,.080)
for x,y in((-3.0,1.55),(3.72,-1.86),(3.75,1.12)): cyl(x,y,TOP,.05,.03,steel,bev=.01)
# Boden, Licht
# Stadt tief unten
cm=bpy.data.materials.new('stadt');cm.use_nodes=True;N=cm.node_tree;t=N.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(HERE+'city.png');bb=N.nodes['Principled BSDF'];bb.inputs['Base Color'].default_value=(0,0,0,1);N.links.new(t.outputs[0],bb.inputs['Emission Color']);bb.inputs['Emission Strength'].default_value=1.3
bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-14),rotation=(0,0,.32));bpy.context.object.data.materials.append(cm)
roof=mat('dach',(.020,.026,.034),.2,.5); lampR=mat('l1',(1,.10,.03),0,.5,em=14); lampC=mat('l2',(.1,.7,1),0,.5,em=6)
for k in range(130):
    x,y=random.uniform(-12,12),random.uniform(-8,8);h=random.uniform(1,6.5);w,dd=random.uniform(.5,1.5),random.uniform(.5,1.5)
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,-14+h/2),rotation=(0,0,.32));o=bpy.context.object;o.scale=(w,dd,h);o.data.materials.append(roof)
    if k%3==0:
        bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,-14+h+.05),rotation=(0,0,.32));o=bpy.context.object;o.scale=(w*.5,.05,.05);o.data.materials.append(random.choice((lampR,lampC)))
def area(loc,to,col,e,sx,sy):
    l=bpy.data.lights.new('l','AREA');l.shape='RECTANGLE';l.size=sx;l.size_y=sy;l.energy=e;l.color=col;o=bpy.data.objects.new('l',l);o.location=loc
    from mathutils import Vector;o.rotation_euler=(Vector(to)-Vector(loc)).to_track_quat('-Z','Y').to_euler();C.objects.link(o)
area((-5,5.5,4.5),(-.5,0,.3),(1,.60,.32),650,4,1.4)
area((6.5,-3.5,3.2),(1.5,-.3,.3),(.20,.72,1),330,.5,4)
area((0,-6.5,2.4),(0,-1,.2),(1,.36,.14),330,8,.5)
area((-1.5,9,7),(0,0,0),(.60,.80,1),900,10,4)
w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.012,.016,.022,1)

S.render.resolution_x=W;S.render.resolution_y=int(W*.68); GW,GH=1500,1020
cam=bpy.data.cameras.new('c');cam.type='PERSP';cam.lens=86;cam.shift_y=-.066;cam.dof.use_dof=True;cam.dof.focus_distance=21.0;cam.dof.aperture_fstop=.09;o=bpy.data.objects.new('c',cam);o.location=(.05,-1.0,21.6);from mathutils import Vector
o.rotation_euler=(Vector((.0,0,.2))-o.location).to_track_quat('-Z','Y').to_euler();C.objects.link(o);S.camera=o;CAM=o

bpy.context.view_layer.update(); M=CAM.matrix_world; FR=[v for v in cam.view_frame(scene=S)]
def world(px,py,z):      # Bildpunkt des Fensters (gespiegelt) -> Ort in dieser Hoehe
    u=1-px/GW; v=1-py/GH; xs=[p.x for p in FR];ys=[p.y for p in FR]; d=Vector((min(xs)+(max(xs)-min(xs))*u,min(ys)+(max(ys)-min(ys))*v,FR[0].z)); d=(M.to_3x3()@d); o=M.translation; t=(z-o.z)/d.z; return o+d*t
from bpy_extras.object_utils import world_to_camera_view
def pix(x,y,z): q=world_to_camera_view(S,CAM,Vector((x,y,z))); return (1-q.x)*GW,(1-q.y)*GH
RZ=.10; e0,e1=world(100,900,RZ),world(1400,900,RZ); RA=math.atan2(e0.y-e1.y,e0.x-e1.x); U=(e0-e1).length/1300
def railrect(px,py,w,h,r): 
    c=world(px,py,RZ); R=rect(0,0,w*U,h*U,r*U); return [(c.x+a*math.cos(RA)-b*math.sin(RA),c.y+a*math.sin(RA)+b*math.cos(RA)) for a,b in R]
steelR=mat('leiste',(.060,.064,.070),1,.34,noise=.05,scale=22,stretch=(.35,22,1)); glass=mat('glas',(.004,.007,.008),0,.08,coat=1)
plate([railrect(750,926,1372,150,16)],RZ-.30,.30,.03,chrome,3); plate([railrect(750,926,1360,138,12)],RZ-.02,.035,.012,steelR,2)
plate([railrect(750,900,392,56,8)],RZ+.005,.03,.010,chrome,2); plate([railrect(750,900,380,44,5)],RZ+.025,.012,.002,glass)
for px in (76,1424):
    for py in (868,984): c=world(px,py,RZ); cyl(c.x,c.y,RZ+.02,.030,.025,steel,bev=.006)
RK=[(140,'SQUEEZE'),(255,'DRIVE'),(370,'SYNTH'),(1130,'SPACE'),(1245,'WOW'),(1360,'NOISE')]
for px,l in RK:
    c=world(px,938,RZ); r=.165; cyl(c.x,c.y,RZ+.03,r*1.22,.03,dark,bev=.01); cyl(c.x,c.y,RZ+.15,r,.24,black,v=48,bev=.03)
    for j in range(24): a=j*math.tau/24+random.uniform(-.01,.01); cyl(c.x+r*math.cos(a),c.y+r*math.sin(a),RZ+.13,.012,.16,black,v=10)
    cyl(c.x,c.y,RZ+.275,r*.74,.012,steel,bev=.004); c=world(px,880,RZ); text(l,c.x,c.y,RZ+.017,.088,rot=RA)
regler(.42,-1.10,.17,'SWING')      # zuletzt, damit der Zufall der anderen Teile gleich bleibt
S.render.engine='CYCLES';S.cycles.samples=SPP;S.cycles.use_denoising=True;S.cycles.max_bounces=5;S.cycles.device='CPU';S.cycles.use_adaptive_sampling=True
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast' if 'AgX - Medium High Contrast' in [l.name for l in type(S.view_settings).bl_rna.properties['look'].enum_items] else 'None';S.view_settings.exposure=.3

KN=[(2.86,-1.10,.17),(2.10,-1.10,.17),(-.40,-1.10,.17),(-1.22,-1.10,.18)]      # VOLUME TONE PICKUP MODE
SW=(.42,-1.10,.17)      # SWING, am Ende der Liste
def f(p): return '{ %.2ff, %.2ff }'%p
if PASS in('dark','places'):
    caps=[pix(x,y,TOP+.29) for x,y,_ in KN]+[pix(*world(px,938,RZ).xy,RZ+.28) for px,_ in RK]+[pix(SW[0],SW[1],TOP+.29)]; rad=[abs(pix(x+r,y,TOP+.29)[0]-pix(x,y,TOP+.29)[0]) for x,y,r in KN]+[abs(pix(.165,0,RZ+.28)[0]-pix(0,0,RZ+.28)[0])]*6+[abs(pix(SW[0]+SW[2],SW[1],TOP+.29)[0]-pix(*SW[:2],TOP+.29)[0])]
    L=['/* where things are in the window: written by tools/design/scene.py */','#pragma once','namespace places {','struct At { float x, y; };']
    L.append('inline constexpr At CAP[11] = { '+', '.join(f(p) for p in caps)+' };'); L.append('inline constexpr float CAPR[11] = { '+', '.join('%.2ff'%q for q in rad)+' };')
    L.append('inline constexpr At SLIDE0 = '+f(pix(DX,-.78,TOP+.17))+', SLIDE1 = '+f(pix(DX,-1.18,TOP+.17))+';')
    z=lambda x,y:(x,y*(.80+.20*(x+9)/(BR+9.55)),SZ-.03*(1-(x+9)/(BR+9.55)))
    L.append('/* the strings: at the bridge, at the 12th fret, at the 5th */')
    L.append('inline constexpr At STR[4][3] = { '+', '.join('{ '+', '.join(f(pix(*z(x,y))) for x in(BR,fx(12),fx(5)))+' }' for y in SY)+' };')
    bx=lambda P,m:(lambda q:'{ %d, %d, %d, %d }'%(min(a for a,_ in q)-m,min(b for _,b in q)-m,max(a for a,_ in q)-min(a for a,_ in q)+2*m,max(b for _,b in q)-min(b for _,b in q)+2*m))([pix(x,y,TOP) for x,y in P])
    L.append('/* what shines: neck pickup, bridge pickup, the two openings */'); L.append('inline constexpr int LIT[4][4] = { '+', '.join([bx(rect(-.55,0,.56,1.16),8),bx(rect(.62,0,.56,1.16),8),bx(cuts[0],10),bx(cuts[1],10)])+' };'); L.append('}')
    open(HERE+'../../src/Places.h','w').write(chr(10).join(L)+chr(10))
if PASS=='places': sys.exit()
if PASS!='slider':
    for q in SL_: q.hide_render=True
else:
    for q in bpy.data.objects: q.visible_camera=q in SL_
    S.render.film_transparent=True; S.render.image_settings.color_mode='RGBA'
if len(sys.argv)>5:      # nur ein Ausschnitt x0,y0,x1,y1 (Fensterpunkte)
    x0,y0,x1,y1=map(float,sys.argv[5].split(',')); S.render.use_border=True; S.render.border_min_x=1-x1/GW; S.render.border_max_x=1-x0/GW; S.render.border_min_y=1-y1/GH; S.render.border_max_y=1-y0/GH
S.render.filepath=OUT;bpy.ops.render.render(write_still=True)

from PIL import Image,ImageOps
im=ImageOps.mirror(Image.open(OUT))
if PASS=='slider': 
    b=im.getbbox(); k=W/GW; p=pix(DX,-.98,TOP+.17); m=int(34*k); cx,cy=int(p[0]*k),int(p[1]*k); im.crop((cx-m,cy-m,cx+m,cy+m)).save(OUT); print('HEBEL',b,cx,cy)
else: im.convert('RGB').save(OUT)
