# 刀の柄頭に下げる飾り(HPのUIの房飾り)を作る
# 使い方: blender -b --python make_charm.py -- 出力フォルダ [render]
# 1BU = 刀のモデルの1単位/100(export_x.py で100倍)。原点が柄頭に付ける点、-Z へ下がる
# 形は HUD の hud_parts.html の tassel: 組紐 → 菊結び → 銀の房頭 → 赤い糸
import bpy, bmesh, math, os, sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = argv[0] if argv else os.path.dirname(os.path.abspath(__file__))
RENDER = 'render' in argv
S = 0.01  # 刀の1単位

bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene

def srgb(h):
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)

def mat(name, hexcol, metal=0.0, rough=0.5):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*srgb(hexcol), 1)
    p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    m.diffuse_color = (*srgb(hexcol), 1)
    m['hex'] = hexcol  # .x には sRGB のまま書く(DxLib は色をそのまま使う)
    return m

M_RED = mat('Cord', '#dc3a48', rough=0.6)
M_RED_L = mat('CordLight', '#ff9aa4', rough=0.6)
M_RED_D = mat('CordDark', '#8a1a24', rough=0.7)
M_SLV = mat('Silver', '#c8ced8', metal=0.35, rough=0.3)
M_SLV_D = mat('SilverDark', '#6a7080', metal=0.35, rough=0.4)
THREAD = [mat('Thread%d' % i, c, rough=0.7) for i, c in enumerate(['#dc3a48', '#8a1a24', '#f0606c', '#b02834', '#ce3240'])]

def link(ob, coll=None):
    (coll or scn.collection).objects.link(ob)
    return ob

def tube(name, pts, radius, m, res=6, taper=None):
    """点の列を太さ radius の管にする(曲線のベベル → メッシュ)"""
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = radius * S
    cu.bevel_resolution = max(0, res // 2 - 1)
    cu.use_fill_caps = True
    sp = cu.splines.new('POLY')
    sp.points.add(len(pts) - 1)
    for i, p in enumerate(pts):
        sp.points[i].co = (p[0] * S, p[1] * S, p[2] * S, 1)
        if taper:
            sp.points[i].radius = taper(i / (len(pts) - 1))
    ob = link(bpy.data.objects.new(name, cu))
    ob.data.materials.append(m)
    return ob

def to_mesh(ob):
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.convert(target='MESH')
    return bpy.context.view_layer.objects.active

def join(name, obs):
    obs = [to_mesh(o) if o.type != 'MESH' else o for o in obs]
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    ob.data.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.shade_smooth()
    return ob

parts = []

# --- 柄頭の金具に付ける銀の輪(穴は X 向き) ---
bpy.ops.mesh.primitive_torus_add(major_radius=1.1 * S, minor_radius=0.32 * S, major_segments=16, minor_segments=6,
                                 location=(0, 0, -0.9 * S), rotation=(0, math.radians(90), 0))
ring = bpy.context.active_object
ring.data.materials.append(M_SLV)
parts.append(ring)

# --- 組紐: 2本がねじれて下がる。上は輪の下の棒に掛かる ---
TW_TOP, TW_BOT = -3.6, -11.6   # ねじれの範囲
KNOT_Z = -14.2                 # 菊結びの中心
CAP_TOP, CAP_BOT = -17.6, -21.4
PITCH = 1.7                    # ねじれ1周の長さ
HR = 0.3                       # ねじれの半径
CR = 0.34                      # 紐の太さ

def strand(side, z0, z1, phase0):
    pts = []
    n = int((z0 - z1) / 0.25)
    for i in range(n + 1):
        z = z0 - (z0 - z1) * i / n
        a = phase0 + 2 * math.pi * (z0 - z) / PITCH + (0 if side > 0 else math.pi)
        pts.append((HR * math.cos(a), HR * math.sin(a), z))
    return pts

# ねじれの上の端で A が -X、B が +X になるように位相を合わせる
def loop_top(side):
    # 輪の下の棒(z=-2.0)に下から掛けて反対へ回る: 半円で真上(x=0)まで
    pts = []
    for i in range(1, 7):
        t = math.pi * i / 12  # 0〜90度
        x = side * 0.62 * math.cos(t)
        z = -2.0 + 0.62 * math.sin(t) - 0.0
        pts.append((x, 0, z))
    return pts

for side, m in ((-1, M_RED), (1, M_RED_L)):
    tw = strand(1 if side < 0 else -1, TW_TOP, TW_BOT, math.pi)  # 上端: side=-1 → -X
    tw = tw[::-1]  # 下から上へ
    up = [(side * 0.62 * u + tw[-1][0] * (1 - u), tw[-1][1] * (1 - u), TW_TOP + (1.6) * u) for u in (0.35, 0.7, 1.0)]
    pts = tw + up + loop_top(side)
    parts.append(tube('Cord%d' % side, pts, CR, m))
N_CORD = len(parts)  # ここまでが紐のフレーム(輪と上の紐)。残りは結び目から下のフレーム

# 菊結びの上下の短い紐
for side, m in ((-1, M_RED), (1, M_RED_L)):
    parts.append(tube('CordLow%d' % side, strand(1 if side < 0 else -1, TW_BOT, KNOT_Z + 1.6, 0), CR, m))
    parts.append(tube('CordLow2%d' % side, strand(1 if side < 0 else -1, KNOT_Z - 2.0, CAP_TOP + 0.2, 0.7), CR, m))

# --- 菊結び: 紐の輪を5つ、花びらのように(正面は ±Y) ---
for k in range(5):
    t = math.radians(k * 72 + 90 + 8)
    r = 1.85
    cx, cz = math.cos(t) * r, KNOT_Z + math.sin(t) * r
    bpy.ops.mesh.primitive_torus_add(major_radius=1.05 * S, minor_radius=0.42 * S, major_segments=14, minor_segments=6,
                                     location=(cx * S, 0, cz * S), rotation=(math.radians(90), 0, 0))
    pet = bpy.context.active_object
    # 外へ伸ばした輪にする(ローカル X を半径の向きに)
    pet.scale = (1.35, 1.0, 0.72)
    pet.rotation_euler = (math.radians(90), -t, 0)
    pet.data.materials.append(M_RED_L if k % 2 else M_RED)
    parts.append(pet)
    # 輪の内側を暗い赤で埋める(穴から後ろが透けないように)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=1.0 * S, segments=12, ring_count=6, location=(cx * S, 0, cz * S))
    fill = bpy.context.active_object
    fill.scale = (1.4, 0.22, 0.95)
    fill.rotation_euler = (0, -t, 0)
    fill.data.materials.append(M_RED_D)
    parts.append(fill)
# 真ん中の銀の玉
bpy.ops.mesh.primitive_uv_sphere_add(radius=1.25 * S, segments=12, ring_count=8, location=(0, 0, KNOT_Z * S))
bead = bpy.context.active_object
bead.scale = (1, 0.8, 1)
bead.data.materials.append(M_SLV)
parts.append(bead)

# --- 房頭: 銀の筒(下へ少し広がる)＋真ん中の溝 ---
def ring_profile(name, prof, m, seg=16):
    """(z, 半径) の列を回して筒にする"""
    bm = bmesh.new()
    rings = []
    for z, r in prof:
        rings.append([bm.verts.new((r * math.cos(2 * math.pi * i / seg) * S, r * math.sin(2 * math.pi * i / seg) * S, z * S)) for i in range(seg)])
    for a, b in zip(rings, rings[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            bm.faces.new((a[i], a[j], b[j], b[i]))
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[-1])
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    ob = link(bpy.data.objects.new(name, me))
    ob.data.materials.append(m)
    return ob

L = CAP_TOP - CAP_BOT
parts.append(ring_profile('CapTop', [(CAP_TOP + 0.5, 0.45), (CAP_TOP + 0.1, 0.95), (CAP_TOP - 0.2, 1.1), (CAP_TOP - L * 0.42, 1.2)], M_SLV))
parts.append(ring_profile('CapGroove', [(CAP_TOP - L * 0.42, 1.08), (CAP_TOP - L * 0.55, 1.08)], M_SLV_D))
parts.append(ring_profile('CapBot', [(CAP_TOP - L * 0.55, 1.28), (CAP_BOT + 0.25, 1.5), (CAP_BOT, 1.42), (CAP_BOT - 0.05, 1.0)], M_SLV))

# --- 房の糸: 房頭の下から広がって垂れる ---
import random
random.seed(7)
threads = []
N = 44
for i in range(N):
    a = 2 * math.pi * i / N + random.uniform(-0.05, 0.05)
    r0 = 1.15 * math.sqrt(random.uniform(0.25, 1.0))
    length = 12.5 + random.uniform(-1.6, 1.0) + 0.6 * math.cos(i * 2.1)
    spread = 0.55 + random.uniform(0, 0.25)
    sway = random.uniform(-0.25, 0.25)
    pts = []
    for k in range(7):
        u = k / 6
        rr = r0 + spread * u * 1.6 * (1 - 0.35 * u)
        aa = a + sway * u
        pts.append((rr * math.cos(aa), rr * math.sin(aa), CAP_BOT + 0.2 - length * u))
    threads.append(tube('Thread%d' % i, pts, 0.16, THREAD[i % 5], res=2, taper=lambda u: 1.0 - 0.45 * u))

cord = join('CharmCord', parts[:N_CORD])
tassel = join('CharmTassel', parts[N_CORD:] + threads)
PIVOT_Z = TW_BOT  # 結び目から下のフレームの支点

for ob in (cord, tassel):
    print('CHARM', ob.name, 'tris', sum(len(p.vertices) - 2 for p in ob.data.polygons))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'SwordCharm.blend'))

# ===== .x に書き出す(フレーム CharmCord の子に CharmTassel。支点で揺らせる) =====
# 座標: Blender(x, y, z) → .x(x, z, y)、刀のモデルと同じ単位(S で割る)
def mesh_x(ob, pivot, mat_index, indent):
    dg = bpy.context.evaluated_depsgraph_get()
    me = ob.evaluated_get(dg).to_mesh()
    me.calc_loop_triangles()
    normals = me.corner_normals
    verts, index, faces, fmat = [], {}, [], []
    for t in me.loop_triangles:
        ids = []
        for li in t.loops:
            co = me.vertices[me.loops[li].vertex_index].co / S - pivot
            n = normals[li].vector
            key = (round(co.x, 3), round(co.y, 3), round(co.z, 3), round(n.x, 3), round(n.y, 3), round(n.z, 3))
            if key not in index:
                index[key] = len(verts)
                verts.append((co.x, co.z, co.y, n.x, n.z, n.y))
            ids.append(index[key])
        faces.append(ids[::-1])
        fmat.append(mat_index[me.materials[t.material_index].name])
    p = indent
    L = ["%sMesh %sMesh {\n%s %d;\n" % (p, ob.name, p, len(verts))]
    L.append(",\n".join("%s %.4f;%.4f;%.4f;" % (p, *v[:3]) for v in verts) + ";\n")
    L.append("%s %d;\n" % (p, len(faces)))
    L.append(",\n".join("%s 3;%d,%d,%d;" % (p, *f) for f in faces) + ";\n")
    L.append("%s MeshNormals {\n%s  %d;\n" % (p, p, len(verts)))
    L.append(",\n".join("%s  %.4f;%.4f;%.4f;" % (p, *v[3:6]) for v in verts) + ";\n")
    L.append("%s  %d;\n" % (p, len(faces)))
    L.append(",\n".join("%s  3;%d,%d,%d;" % (p, *f) for f in faces) + ";\n%s }\n" % p)
    used = sorted(set(fmat))
    local = {m: i for i, m in enumerate(used)}
    L.append("%s MeshMaterialList {\n%s  %d;\n%s  %d;\n" % (p, p, len(used), p, len(faces)))
    L.append(",\n".join("%s  %d" % (p, local[m]) for m in fmat) + ";\n")
    L.append("".join("%s  {M%d}\n" % (p, m) for m in used) + "%s }\n%s}\n" % (p, p))
    ob.evaluated_get(dg).to_mesh_clear()
    return "".join(L)

mats = []
for ob in (cord, tassel):
    for m in ob.data.materials:
        if m.name not in [x.name for x in mats]:
            mats.append(m)
mat_index = {m.name: i for i, m in enumerate(mats)}
X = ["xof 0303txt 0032\n"]
for i, m in enumerate(mats):
    h = m['hex'].lstrip('#')
    c = [int(h[k:k + 2], 16) / 255 for k in (0, 2, 4)]
    X.append("Material M%d {\n %.4f;%.4f;%.4f;1.0;;\n 10.0;\n 0.0;0.0;0.0;;\n 0.0;0.0;0.0;;\n}\n" % (i, c[0], c[1], c[2]))
piv = Vector((0, 0, PIVOT_Z))
X.append("Frame CharmCord {\n FrameTransformMatrix { 1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1;; }\n")
X.append(mesh_x(cord, Vector((0, 0, 0)), mat_index, " "))
X.append(" Frame CharmTassel {\n  FrameTransformMatrix { 1,0,0,0,0,1,0,0,0,0,1,0,0,%.4f,0,1;; }\n" % PIVOT_Z)
X.append(mesh_x(tassel, piv, mat_index, "  "))
X.append(" }\n}\n")
with open(os.path.join(OUT, 'SwordCharm.x'), 'w', encoding='utf-8') as f:
    f.write("".join(X))
print('XOUT', os.path.join(OUT, 'SwordCharm.x'))

if not RENDER:
    sys.exit(0)

# ===== 確認用のレンダー(柄頭の仮の形を置く。書き出さない) =====
stub = bpy.data.collections.new('Stub')
scn.collection.children.link(stub)
# 刀の柄は楕円(幅 x±2.1・z±4.4)。柄頭は y=-23.2、飾りの原点はその少し下
bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=1 * S, depth=14 * S, location=(0, 0, 7 * S))
hilt = bpy.context.active_object
hilt.scale = (2.1, 4.4, 1)
hilt.data.materials.append(mat('Hilt', '#1a1416', rough=0.8))
bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=1 * S, depth=1.2 * S, location=(0, 0, 0.6 * S))
kas = bpy.context.active_object
kas.scale = (2.3, 4.6, 1)
kas.data.materials.append(M_SLV)
for o in (hilt, kas):
    scn.collection.objects.unlink(o)
    stub.objects.link(o)

try:
    scn.render.engine = 'BLENDER_EEVEE'
except TypeError:
    scn.render.engine = 'BLENDER_EEVEE_NEXT'
scn.render.resolution_x, scn.render.resolution_y = 720, 1080
scn.render.film_transparent = False
w = bpy.data.worlds.new('W')
w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (0.02, 0.018, 0.022, 1)
w.node_tree.nodes['Background'].inputs[1].default_value = 1.0
scn.world = w
scn.view_settings.view_transform = 'Standard'

def light(name, rot, energy, col=(1, 1, 1)):
    l = bpy.data.lights.new(name, 'SUN')
    l.energy = energy
    l.color = col
    o = link(bpy.data.objects.new(name, l))
    o.rotation_euler = [math.radians(v) for v in rot]
light('Key', (50, 0, 35), 3.5)
light('Rim', (60, 0, 200), 2.5, (1.0, 0.85, 0.85))
light('Fill', (80, 0, -80), 0.8)

cam_d = bpy.data.cameras.new('Cam')
cam_d.type = 'ORTHO'
cam = link(bpy.data.objects.new('Cam', cam_d))
scn.camera = cam

def shot(name, yaw_deg, pitch_deg, center_z, scale, res=(720, 1080)):
    scn.render.resolution_x, scn.render.resolution_y = res
    cam_d.ortho_scale = scale * S
    y, p = math.radians(yaw_deg), math.radians(pitch_deg)
    d = Vector((math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p)))
    c = Vector((0, 0, center_z * S))
    cam.location = c + d * 1.0
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    scn.render.filepath = os.path.join(OUT, 'out', name + '.png')
    bpy.ops.render.render(write_still=True)

shot('front', 0, 0, -14, 42)
shot('side', 90, 0, -14, 42)
shot('diag', 35, 20, -14, 42)
shot('knot', 25, 10, -12, 18, (1080, 1080))
