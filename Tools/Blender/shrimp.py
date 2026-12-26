# Builds the Religious Shrimp in Blender: mesh, skeleton, idle and run. Everything is made here, so change a number and run it again.
# Usage: python shrimp.py <out folder> [nobake]      (needs "pip install bpy", or: blender -b -P shrimp.py -- <out folder>)
# X is forward, Y is its left, Z is up. Sizes are in cm and become metres in the file.
import bpy, bmesh, sys, math, random
from math import sin, cos, pi, radians, degrees
from mathutils import Vector, Matrix, noise
A = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
OUT, BAKE = A[0], 'nobake' not in A
random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True)
SC = bpy.context.scene
PARTS = []
def V(*p): return Vector(p)
def lerp(a, b, k): return a + (b - a) * k
def smooth(k): k = max(0, min(1, k)); return k * k * (3 - 2 * k)
def table(rows, x):	# smooth reading of a row of numbers, first column is where
	if x <= rows[0][0]: return rows[0][1:]
	for i in range(len(rows) - 1):
		a, b = rows[i], rows[i + 1]
		if x <= b[0]:
			t = (x - a[0]) / (b[0] - a[0]); p = rows[max(0, i - 1)]; n = rows[min(len(rows) - 1, i + 2)]; out = []
			for j in range(1, len(a)):
				m0 = (b[j] - p[j]) / max(1e-6, b[0] - p[0]) * (b[0] - a[0]); m1 = (n[j] - a[j]) / max(1e-6, n[0] - a[0]) * (b[0] - a[0])
				out.append((2*t**3-3*t*t+1)*a[j] + (t**3-2*t*t+t)*m0 + (3*t*t-2*t**3)*b[j] + (t**3-t*t)*m1)
			return tuple(out)
	return rows[-1][1:]

# ---------- Materials ----------
def hexc(h): return tuple(((c / 255) / 12.92 if c / 255 <= .04045 else ((c / 255 + .055) / 1.055) ** 2.4) for c in (int(h[i:i+2], 16) for i in (0, 2, 4)))
MATS = {}
def material(name, base, dark, rough, metal=0, scale=14, bump=.25, dust=.35, speck=None, glow=0):
	m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; N = T.nodes; L = T.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
	geo = N.new('ShaderNodeTexCoord'); fr = N.new('ShaderNodeNewGeometry')
	def noise_(s, d=5, r=.6): n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = s; n.inputs['Detail'].default_value = d; n.inputs['Roughness'].default_value = r; L.new(geo.outputs['Object'], n.inputs['Vector']); return n.outputs[0]
	def ramp(src, a, b_, ca, cb): r = N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = a; r.color_ramp.elements[1].position = b_; r.color_ramp.elements[0].color = (*ca, 1); r.color_ramp.elements[1].color = (*cb, 1); L.new(src, r.inputs[0]); return r.outputs[0]
	def mixc(f, a, c, mode='MIX'):
		x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = mode; I = [i for i in x.inputs if i.enabled]
		for s, v in zip(I, (f, a, c)):
			if hasattr(v, 'is_linked'): L.new(v, s)
			else: s.default_value = v if isinstance(v, (int, float)) else (*v, 1)
		return next(o for o in x.outputs if o.enabled)
	col = ramp(noise_(scale), .32, .68, dark, base)
	if speck: col = mixc(ramp(noise_(scale * 7, 2), .6, .68, (0, 0, 0), (.6, .6, .6)), col, speck)
	ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .07; ao.samples = 12
	col = mixc(ramp(ao.outputs['AO'], .25, .9, (1, 1, 1), (0, 0, 0)), col, tuple(c * .22 for c in dark))
	edge = ramp(fr.outputs['Pointiness'], .515, .56, (0, 0, 0), (.55, .55, .55)); col = mixc(edge, col, tuple(min(1, c * 1.5 + .06) for c in base))
	sep = N.new('ShaderNodeSeparateXYZ'); L.new(fr.outputs['Normal'], sep.inputs[0]); mul = N.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; L.new(sep.outputs[2], mul.inputs[0]); L.new(noise_(9, 8, .7), mul.inputs[1])
	col = mixc(ramp(mul.outputs[0], .3, .6, (0, 0, 0), (dust,) * 3), col, hexc('A89E98'))	# ash settles on what faces up
	ro = ramp(noise_(scale * 1.7), .3, .7, (max(.05, rough - .13),) * 3, (min(1, rough + .15),) * 3)
	bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = bump; bp.inputs['Distance'].default_value = .006; L.new(noise_(scale * 5, 6, .65), bp.inputs['Height'])
	L.new(bp.outputs[0], b.inputs['Normal']); L.new(col, b.inputs['Base Color']); L.new(ro, b.inputs['Roughness']); b.inputs['Metallic'].default_value = metal
	if glow: b.inputs['Emission Color'].default_value = (*base, 1); b.inputs['Emission Strength'].default_value = glow
	MATS[name] = dict(m=m, col=col, ro=ro, metal=metal); return m
material('Prawn', hexc('DE6A48'), hexc('B0432C'), .38, speck=hexc('F2A184'), bump=.18)
material('PrawnDark', hexc('96382A'), hexc('5E1F1B'), .42, bump=.2, speck=hexc('B65A42'))
material('Belly', hexc('F0B392'), hexc('D58362'), .45, bump=.15, dust=.1)
material('Cloth', hexc('DDD3BE'), hexc('B4A88F'), .92, scale=9, bump=.5, dust=.15)
material('ClothDark', hexc('8C806C'), hexc('5C5145'), .95, scale=9, bump=.5, dust=.1)
material('Red', hexc('9A2320'), hexc('5C1214'), .88, scale=10, bump=.45, dust=.12)
material('Gold', hexc('F0A830'), hexc('A8691A'), .3, 1, bump=.25, dust=.12)
material('Wood', hexc('4A3730'), hexc('231A1C'), .62, bump=.6, dust=.2)
material('Rope', hexc('CDB98E'), hexc('86714B'), .9, bump=.5, dust=.1)
material('Pearl', hexc('C6D4E6'), hexc('8FA3C0'), .22, bump=.05, dust=.1)
material('Eye', hexc('140C12'), hexc('08050A'), .12, bump=0, dust=0)
MATS['Eye']['m'].node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value = 1

# ---------- Shapes ----------
def finish(name, bm, mat, bone, sub=0, thick=0, flat=False, two=None):
	"""bone: a bone's name, or a function of a point in cm that gives {bone: share}. two: function of a face's middle in cm that names its material."""
	me = bpy.data.meshes.new(name); names = [mat]
	if two:
		for f in bm.faces:
			n = two(f)
			if n not in names: names.append(n)
			f.material_index = names.index(n)
	bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
	for n in names: me.materials.append(MATS[n]['m'])
	ob = bpy.data.objects.new(name, me); SC.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob
	for p in me.polygons: p.use_smooth = not flat
	if thick: m = ob.modifiers.new('s', 'SOLIDIFY'); m.thickness = thick / 100; m.offset = -1; m.use_rim = True
	if sub: m = ob.modifiers.new('d', 'SUBSURF'); m.levels = m.render_levels = sub
	if ob.modifiers:
		ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); new = bpy.data.meshes.new_from_object(ev); ob.modifiers.clear(); ob.data = new
	me = ob.data; groups = {}
	for v in me.vertices:
		w = {bone: 1} if isinstance(bone, str) else bone(v.co * 100)
		for b, k in w.items():
			if k > .001: groups.setdefault(b, ob.vertex_groups.new(name=b) if b not in groups else groups[b]).add([v.index], k, 'REPLACE')
	PARTS.append(ob); return ob
def grid(rows, around=True, cap=(False, False)):
	"""rows of points, joined into a skin"""
	bm = bmesh.new(); R = [[bm.verts.new(p / 100) for p in r] for r in rows]; n = len(R[0])
	for a, b in zip(R, R[1:]):
		for i in range(n if around else n - 1): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
	for on, r in ((cap[0], R[0]), (cap[1], R[-1])):
		if on:
			c = bm.verts.new(sum((v.co for v in r), V(0, 0, 0)) / n)
			for i in range(n): bm.faces.new((r[i], r[(i + 1) % n], c))
	return bm
def spline(P, n):
	"""a smooth line through points, n steps"""
	P = [Vector(p) for p in P]; out = []
	for i in range(n + 1):
		t = i / n * (len(P) - 1); k = min(int(t), len(P) - 2); f = t - k; a, b = P[k], P[k + 1]; p = P[k - 1] if k else a * 2 - b; q = P[k + 2] if k + 2 < len(P) else b * 2 - a
		m0, m1 = (b - p) / 2, (q - a) / 2; out.append(a * (2*f**3-3*f*f+1) + m0 * (f**3-2*f*f+f) + b * (3*f*f-2*f**3) + m1 * (f**3-f*f))
	return out
def frames(P, up=V(0, 0, 1)):
	F = []; x = None
	for i, p in enumerate(P):
		z = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized()
		if x is None: x = up - z * up.dot(z); x = x if x.length > .05 else V(1, 0, 0) - z * z.x
		x = (x - z * x.dot(z)).normalized(); F.append((p, x, z.cross(x), z))
	return F
def tube(name, P, rad, mat, bone, n=12, steps=None, up=V(0, 0, 1), cap=(True, True), sub=0, shape=None, thick=0, two=None):
	"""a tube along a line. rad(t) gives one radius or (up, side). shape(angle, t) scales it, 0 is up."""
	P = spline(P, steps) if steps else [Vector(p) for p in P]; rows = []
	for i, (p, x, y, z) in enumerate(frames(P, up)):
		t = i / (len(P) - 1); r = rad(t) if callable(rad) else rad; a, b = r if isinstance(r, tuple) else (r, r)
		rows.append([p + (x * cos(u) * a + y * sin(u) * b) * (shape(u, t) if shape else 1) for u in (2 * pi * k / n for k in range(n))])
	return finish(name, grid(rows, True, cap), mat, bone, sub, thick, two=two)
def ball(name, at, r, mat, bone, seg=20, turn=None, cut=None):
	bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=seg // 2 + 2, radius=1); r = r if isinstance(r, tuple) else (r, r, r)
	if cut is not None: bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, cut), plane_no=(0, 0, 1), clear_inner=True)
	M = Matrix.Translation(Vector(at) / 100) @ (turn or Matrix()).to_4x4() @ Matrix.Diagonal((r[0] / 100, r[1] / 100, r[2] / 100, 1)); bm.transform(M); return finish(name, bm, mat, bone, thick=.5 if cut is not None else 0)
def ring(name, at, R, r, mat, bone, normal=V(1, 0, 0), n=40, m=8, wob=None):
	z = normal.normalized(); x = V(0, 1, 0) if abs(z.y) < .9 else V(1, 0, 0); x = (x - z * x.dot(z)).normalized(); y = z.cross(x); at = Vector(at); rows = []
	R = R if isinstance(R, tuple) else (R, R); r = r if isinstance(r, tuple) else (r, r)
	for i in range(n):
		u = 2 * pi * i / n; d = x * cos(u) + y * sin(u); c = at + x * cos(u) * R[0] + y * sin(u) * R[1]; rows.append([c + d * cos(v) * r[0] + z * sin(v) * r[1] for v in (2 * pi * k / m for k in range(m))])
	bm = grid(rows + [rows[0]]); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); return finish(name, bm, mat, bone)
def lerpw(a, b, k): return {a: 1 - smooth(k), b: smooth(k)}

# ---------- Skeleton ----------
HIP, THIGH, SHIN = 74, 35, 35
BONES = {}	# name: (parent, head, tail)
def bone(name, parent, a, b): BONES[name] = (parent, Vector(a), Vector(b))
bone('root', None, (0, 0, 0), (12, 0, 0)); bone('body', 'root', (0, 0, 74), (0, 0, 100)); bone('chest', 'body', (0, 0, 100), (1, 0, 132)); bone('head', 'chest', (1, 0, 134), (4, 0, 152))
SHO, ELB, WRI = {}, {}, {}
for s, S in (('L', 1), ('R', -1)):
	bone('thigh.' + s, 'body', (0, S * 9, HIP), (0, S * 9, HIP - THIGH)); bone('shin.' + s, 'thigh.' + s, (0, S * 9, HIP - THIGH), (0, S * 9, 4)); bone('foot.' + s, 'shin.' + s, (0, S * 9, 4), (16, S * 9, 3))
	SHO[s] = V(-1, S * 19, 121); ELB[s] = V(-2, S * 35, 99); WRI[s] = V(20, S * 34, 112 if S > 0 else 100)
	bone('upperarm.' + s, 'chest', SHO[s], ELB[s]); bone('forearm.' + s, 'upperarm.' + s, ELB[s], WRI[s]); bone('claw.' + s, 'forearm.' + s, WRI[s], WRI[s] + (V(9, -3, 13) if S > 0 else V(13, 0, 2)))
bone('staff', 'claw.R', (33, -34, 101), (33, -34, 131))
TP, TD, TL = [V(-12, 0, 90)], [], []; a = 108
for i in range(7):
	TD.append(V(-sin(radians(a)), 0, cos(radians(a)))); TL.append(16.5 - i * .9 if i < 6 else 24); TP.append(TP[-1] + TD[-1] * TL[-1]); a += 9 + i * 4.6 if i < 5 else -16
	bone(f'tail{i+1}', f'tail{i}' if i else 'body', TP[-2], TP[-1])
SK = [(f'skirt{i}', radians(u)) for i, u in enumerate((62, 118, 162, 198, 242, 298))]

# ---------- Head ----------
def carapace():
	rows = [(-17, 144, 3.5, 4), (-14, 146, 9.5, 10), (-7, 149, 13.6, 13), (2, 151, 14.6, 13.6), (11, 151.5, 13, 12), (19, 151, 10, 9.6), (26, 149.6, 7, 7), (31, 148, 4, 4.4), (33, 147.2, 1.2, 1.5)]; R = []
	for i in range(37):
		x = -17 + 50 * i / 36; z, h, w = table(rows, x); r = []
		for k in range(36):
			u = 2 * pi * k / 36; c, s = cos(u), sin(u); up = h * (1.0 if c > 0 else .86); g = 1
			g -= .075 * math.exp(-((x + 3 + 5 * c) / 1.7) ** 2) * smooth((c + .75) * 1.6)			# the groove across the neck
			g -= .05 * math.exp(-((x - 12 + 9 * s * s) / 1.5) ** 2) * (c < .55)						# and one along the cheek
			g += .05 * math.exp(-(s / .2) ** 2) * (c > 0) * smooth((x + 12) / 12)						# keel down the middle
			r.append(V(x - 3 * max(0, -c) * smooth((x - 14) / 20), s * w * g, z + c * up * g))
		R.append(r)
	bm = grid(R, True, (True, True)); bm.faces.index_update()
	return finish('carapace', bm, 'Prawn', 'head', 1, two=lambda f: 'Prawn' if f.index >= 36 * 36 else 'PrawnDark' if f.index // 36 == 5 else 'Belly' if 11 < f.index % 36 < 24 else 'Prawn')
carapace()
# Rostrum: a saw of a brow, rising
tube('rostrum', [(-2, 0, 163), (10, 0, 164.4), (22, 0, 164), (34, 0, 167), (47, 0, 173.5)], lambda t: (3.6 * (1 - t) ** .7 + .25, 2.3 * (1 - t) ** .8 + .2), 'PrawnDark', 'head', 10, 22, sub=1)
for i in range(7):
	t = i / 6; x = lerp(6, 39, t); z = table([(6, 166), (22, 166.4), (34, 168.4), (39, 170.6)], x)[0]; h = lerp(5.6, 2.6, t); tube(f'tooth{i}', [(x, 0, z - 1), (x + h * .35, 0, z + h * .55), (x + h * 1.1, 0, z + h)], lambda t: (1.5 * (1 - t) + .12, .9 * (1 - t) + .1), 'Prawn', 'head', 7, 5)
for S in (1, -1):
	def P(x, y, z): return V(x, y * S, z)
	E = P(19, 14.4, 160)
	tube('stalk', [P(12, 6, 155.5), P(15.5, 9.6, 158.3), E], lambda t: lerp(3.4, 3.9, t), 'PrawnDark', 'head', 12, 8, sub=1)
	ball('eye', E, 5.9, 'Eye', 'head', 28)
	# Heavy lids. It has been awake a long time, and it forgives you
	look = Matrix.Rotation(radians(-12 * S), 3, 'X') @ Matrix.Rotation(radians(-9), 3, 'Y'); ball('lid', E + V(-.3, 0, .1), 6.7, 'Prawn', 'head', 28, look, .2)
	ring('lidrim', E + look @ V(-.3, 0, 1.3), 6.55, .5, 'PrawnDark', 'head', look @ V(0, 0, 1), 28, 6)
	# Long feelers, sweeping up and back over the shoulders
	F = [P(28, 3.6, 149), P(43, 7, 157), P(52, 12, 176), P(44, 18, 197), P(22, 24, 208), P(-8, 30, 203), P(-34, 36, 186)]; side = 'L' if S > 0 else 'R'
	for i in range(3): bone(f'feeler{i+1}.{side}', f'feeler{i}.{side}' if i else 'head', F[i * 2], F[i * 2 + 2])
	def fw(c, F=F, side=side):
		q = min(range(61), key=lambda k: (c - FS[k]).length_squared) / 60 * 3; i = min(2, int(q)); f = q - i
		return lerpw(f'feeler{i+1}.{side}', f'feeler{i+2}.{side}', (f - .5) * 1.0 + .0) if i < 2 and f > .5 else {f'feeler{i+1}.{side}': 1}
	FS = spline(F, 60)
	tube('feeler', F, lambda t: 1.25 * (1 - t) ** .75 + .22, 'Prawn', fw, 8, 60, shape=lambda u, t: 1 + .1 * sin(t * 190))
	tube('feelerbase', [P(23, 3.4, 147.6), P(28, 3.7, 149.2), P(31.5, 4.4, 151)], lambda t: 3 - t * 1.1, 'PrawnDark', 'head', 10, 6, sub=1)
	for i, (y, z) in enumerate(((5, 168), (11, 160))): tube('antennule', [P(29, 2 + i, 151), P(38, 3 + y * .3, lerp(152, z, .3)), P(52, 2 + y, z), P(60, 2 + y * 1.5, z + 1)], lambda t: .85 * (1 - t) + .16, 'Prawn', 'head', 6, 14)
	# Paddles beside the mouth
	rows = [[P(24 + 17 * t, 5.5 + 4.5 * t + w * lerp(2, 3.4, sin(pi * min(1, t * 1.15) * .8)) * (1 - .55 * t ** 4), 146.2 + 1.6 * (1 - w * w) + 2 * t) for w in (-1, -.5, 0, .5, 1)] for t in (i / 9 for i in range(10))]
	finish('paddle', grid(rows, False), 'PrawnDark', 'head', 1, .7)
	# A beard of little legs, folded as if in prayer
	for i in range(5): tube(f'beard{i}', [P(23 - i * 4.4, 2.2 + i * .9, 142.5 - i * .3), P(27 - i * 4, 4.2 + i * 1.2, 137 - i * .8), P(26 - i * 3.6, 3.4 + i, 130 - i * 1.0), P(22.4 - i * 2.8, 1.8 + i * .8, 124 + i * .9)], lambda t: 1.75 * (1 - t) ** .8 + .22, 'Prawn' if i % 2 == 0 else 'Belly', 'head', 8, 14)
	tube('spine', [P(6, 10.6, 157), P(11, 12.4, 158.6), P(15.5, 13, 158.5)], lambda t: 1.5 * (1 - t) + .1, 'PrawnDark', 'head', 7, 6)
# Halo: beaten gold, not quite straight
HN = V(1, .07, .17).normalized(); HC = V(-17, 0, 163)
ring('halo', HC, 25, (1.9, .75), 'Gold', 'head', HN, 72, 8); ring('halo2', HC, 20.6, .55, 'Gold', 'head', HN, 60, 6)
hy = (V(0, 1, 0) - HN * HN.y).normalized(); hz = HN.cross(hy)
for i in range(24):
	u = 2 * pi * i / 24; d = hy * cos(u) + hz * sin(u); long = 11.5 if i % 2 == 0 else 5.5; side = HN.cross(d); w = 1.9 if i % 2 == 0 else 1.3
	rows = [[HC + d * (26 + long * t) + (side * cos(q) * w + HN * sin(q) * .7) * ((1 - t) + .04) for q in (2 * pi * k / 6 for k in range(6))] for t in (0, .35, .7, 1)]; finish('ray', grid(rows, True, (True, True)), 'Gold', 'head')
	if i % 6 == 3: ball('halopearl', HC + d * 23, 1.2, 'Pearl', 'head', 10)
tube('halostem', [(-11, 0, 143), (-17, 0, 147), HC - hz * -20.6 if (HC + hz * 20.6).z < HC.z else HC - hz * 20.6], .9, 'Gold', 'head', 8, 8)

# ---------- Body ----------
for i in range(3): tube(f'neck{i}', [(-1 + i * .4, 0, 126 + i * 4.5), (-.5 + i * .4, 0, 129 + i * 4.5), (i * .4, 0, 132.4 + i * 4.5)], lambda t, i=i: (11.4 - i * .8 - 1.6 * t, 12.6 - i * .9 - 1.6 * t), 'PrawnDark' if i % 2 else 'Prawn', 'chest' if i < 2 else 'head', 24, 6, up=V(1, 0, 0), sub=1)
for i in range(6):	# belly plates, seen where the robe hangs open
	z = 66 + i * 9.6; w = table([(66, 14, 16), (80, 17, 19), (105, 18, 21), (122, 15, 19)], z); tube(f'belly{i}', [(0, 0, z + 10.4), (0, 0, z + 5), (0, 0, z + 1.5), (0, 0, z)], lambda t, w=w: (w[0] + 1.8 * t * t - 2 * (t > .99), w[1] + 1.5 * t * t - 2 * (t > .99)), 'Belly' if i % 2 else 'Prawn', 'body' if i < 4 else 'chest', 32, 8, up=V(1, 0, 0), sub=0)
ROBE = [(34, 29, 32), (46, 27.5, 30.5), (60, 24.6, 28), (74, 22.4, 26), (85, 20.6, 24.4), (96, 21, 25), (108, 21.4, 26), (118, 19.6, 24.6), (126, 14, 17), (131, 11.4, 13)]
def robe(u, z, out=0):	# a point on the robe: u is the angle from straight ahead
	a, b = table(ROBE, z); k = smooth((92 - z) / 55); f = 1 + k * (.05 * sin(u * 13 + 1.2 * sin(u * 3)) + .035 * sin(u * 7 + 1) + .02 * noise.noise(V(u * 3, z * .05, 2))) + .012 * sin(u * 22) * smooth((112 - z) / 30) * smooth((z - 78) / 10)
	return V(cos(u) * a * f + cos(u) * out - 1, sin(u) * b * f + sin(u) * out, z)
def rw(c):	# cloth follows the body, and its hem follows six bones that sway
	k = smooth((82 - c.z) / 34)
	if k <= 0: return {'body': 1 - smooth((c.z - 92) / 16), 'chest': smooth((c.z - 92) / 16)}
	u = math.atan2(c.y, c.x + 1) % (2 * pi); w = {n: max(0, 1 - abs(math.remainder(u - q, 2 * pi)) / radians(58)) ** 1.5 for n, q in SK}; t = sum(w.values()) or 1; w = {n: x / t * k for n, x in w.items()}
	if t == 1 and not any(w.values()): return {'body': 1}
	w['body'] = 1 - k; return w
for n, q in SK: bone(n, 'body', robe(q, 78), robe(q, 34))
def hem(u): return 33 + 2.6 * noise.noise(V(u * 5, 1, 7)) + 1.6 * abs(sin(u * 9))
OPEN = radians(33); NU, NZ = 132, 40; rows = []
for j in range(NZ + 1): rows.append([robe(u, lerp(hem(u), 130, j / NZ)) for u in (lerp(OPEN + radians(6) * smooth((1 - j / NZ) * 1.4), 2 * pi - OPEN - radians(6) * smooth((1 - j / NZ) * 1.4), i / NU) for i in range(NU + 1))])
def robemat(f, n=[0]):
	c = f.calc_center_median() * 100; i = f.index % NU; j = f.index // NU; return 'Gold' if j in (1, 2) or (j == 4) else 'Red' if j == 3 else 'Gold' if i in (0, NU - 1) else 'Cloth'
bm = grid(rows, False); bm.faces.index_update(); finish('robe', bm, 'Cloth', rw, 0, 1.1, two=robemat)
rows = [[robe(u, lerp(39, 78, j / 14), -2.4) for u in (lerp(OPEN + .1, 2 * pi - OPEN - .1, i / 70) for i in range(71))] for j in range(15)]; finish('lining', grid(rows, False), 'ClothDark', rw)
# A cape over the shoulders, and a stole with a bell sewn on each end
def cape(u, t):
	a, b, z = table([(0, 11, 12.4, 134), (.18, 13.6, 17, 132), (.45, 20, 29, 125.5), (.75, 24.5, 34.5, 116), (1, 26.8, 36.5, 107)], t); k = smooth((t - .25) / .75); f = 1 + k * (.045 * sin(u * 12 + .8 * sin(u * 2)) + .025 * sin(u * 7 + 2)); return V(cos(u) * a * f - 1, sin(u) * b * f, z - 4 * k * abs(sin(u)) + 1.2 * k * sin(u * 12))
def cw(c): k = .45 * smooth((abs(c.y) - 17) / 13) * smooth((130 - c.z) / 12); return {'chest': 1 - k, 'upperarm.' + ('L' if c.y > 0 else 'R'): k}
rows = [[cape(2 * pi * i / 112, j / 16) for i in range(112)] for j in range(17)]; bm = grid(rows); bm.faces.index_update(); finish('cape', bm, 'Cloth', cw, 0, 1.2, two=lambda f: 'Gold' if f.index // 112 in (14, 15) else 'Red' if f.index // 112 == 13 else 'Cloth')
tube('collar', [(-1, 0, 131), (-1, 0, 134), (-.5, 0, 138.5)], lambda t: (12.6 - .8 * t, 14 - 1.2 * t), 'Red', 'chest', 40, 6, up=V(1, 0, 0), cap=(False, False), thick=1.1); ring('collartrim', (-.5, 0, 138.5), (12.5, 11.3), .7, 'Gold', 'chest', V(0, 0, 1), 40, 6)
for S in (1, -1):
	LINE = [cape(radians(20 + 8 * S * 0), .08), cape(radians(24), .4), cape(radians(25), .72)]; LINE = [V(p.x + 1.6, p.y, p.z) for p in LINE] + [robe(radians(36), z, o) for z, o in ((104, 5), (92, 3.4), (84, 4.4), (72, 3.2), (58, 2.8), (47, 2.8))]
	C = spline(LINE, 48); rows = []
	for i, p in enumerate(C):
		w = 5.4 + 1.6 * smooth((i - 20) / 28); out = V(p.x + 1, p.y * .9, 0).normalized(); sd = V(-out.y, out.x, 0); rows.append([V(q.x, q.y * S, q.z) for q in (p + sd * w * k + out * (.5 * (1 - k * k)) for k in (-1, -.86, -.45, 0, .45, .86, 1))])
	bm = grid(rows, False); bm.faces.index_update(); finish('stole', bm, 'Red', lambda c: rw(c) if c.z < 105 else {'chest': 1}, 0, .9, two=lambda f: 'Gold' if f.index % 6 in (0, 5) or f.index // 6 in (45, 44, 42) else 'Red')
	e = C[-1]; e = V(e.x + .6, e.y * S, e.z)
	p = C[37]; o = V(p.x + 1, p.y * .9, 0).normalized()
	for du, dz in ((0, 0), (0, 2.6), (0, 5.2), (0, -2.6), (0, -5.2), (0, -7.8), (2.6, 2.6), (-2.6, 2.6)): q = p + V(-o.y, o.x, 0) * du + V(0, 0, dz) + o * 1.1; ball('bead', V(q.x, q.y * S, q.z), 1.15, 'Gold', rw, 8)
	prof = [(0, .8), (1.2, 2.4), (4, 3.1), (7, 3.9), (8.4, 5), (8.8, 4.6)]
	finish('stolebell', grid([[e + V(cos(u) * r, sin(u) * r, -d) for u in (2 * pi * k / 16 for k in range(16))] for d, r in prof], True, (True, False)), 'Gold', rw, 1, .5); ball('clapper', e - V(0, 0, 8.6), 1.2, 'Wood', rw, 10)
# Rope belt: two strands wound round each other, and a hanging end
for h in (0, pi):
	pts = []
	for i in range(241): u = 2 * pi * i / 240; o = robe(u, 85, 3.2); q = u * 34 + h; r = V(cos(u), sin(u), 0); pts.append(V(o.x, o.y, 86) + r * cos(q) * 1.15 + V(0, 0, 1) * sin(q) * 1.15)
	tube('belt', pts, 1.3, 'Rope', 'body', 7)
	top = robe(radians(-8), 85, 7.5); pts = [V(top.x + 1.5 * sin(t * 3), top.y + 1.5 * t, lerp(85, 53, t)) + V(cos(t * 30 + h), sin(t * 30 + h), 0) * .95 for t in (i / 70 for i in range(71))]; tube('cord', pts, 1.05, 'Rope', 'body', 7)
ball('knot', robe(radians(-8), 85, 6.4) + V(0, 0, .5), (3, 3.4, 3), 'Rope', 'body', 16)
for i in range(12): u = 2 * pi * i / 12; tube('tassel', [(23.6 + cos(u) * .6, -1.4 + sin(u) * .6, 54), (23.6 + cos(u) * 1.8, -1.4 + sin(u) * 1.8, 49), (23.6 + cos(u) * 2.3, -1.4 + sin(u) * 2.3, 44)], lambda t: .75 - .3 * t, 'Rope', 'body', 5, 5)
# Prayer beads at its right hip
for i in range(17):
	u = 2 * pi * i / 17; o = robe(radians(-68), 74, 4.4); t = V(-sin(radians(-68)), cos(radians(-68)), 0); ball('prayer', o + t * sin(u) * 6 + V(0, 0, 1 + cos(u) * 11) , 1.95 if i % 6 else 2.5, 'Gold' if i % 6 == 0 else 'Wood', 'body', 12)

# ---------- Tail ----------
for i in range(6):
	p, d, L = TP[i], TD[i], TL[i]; x = V(-d.z, 0, d.x); x = x if x.x * -1 + x.z > 0 else -x; r = 17 - i * 1.75; rows = []	# x points out of its back
	for t, k in ((-.34, .80), (-.2, .9), (0, .96), (.25, 1.0), (.55, 1.02), (.85, 1.045), (1.02, 1.05), (1.06, 1.0), (1.02, .93)):
		row = []
		for j in range(36):
			u = 2 * pi * j / 36; c, s = cos(u), sin(u); flap = math.exp(-((c + .42) / .3) ** 2) * smooth((t + .1) / .5); h = 1 + .06 * math.exp(-(s / .22) ** 2) * (c > 0)	# side flaps, and a keel
			row.append(p + d * L * (t + flap * .16) + x * r * k * (c if c > 0 else c * .82) * h - x * flap * 3.6 + V(0, 1, 0) * r * k * s * 1.04 * (1 + flap * .09))
		rows.append(row)
	bm = grid(rows); bm.faces.index_update(); finish(f'tail{i}', bm, 'Prawn', f'tail{i+1}', 1, two=lambda f, i=i: 'Belly' if (f.index % 36) in range(14, 22) else 'PrawnDark' if f.index // 36 in (4, 5, 6, 7) else 'Prawn')
	for S in (1, -1):	# swimming legs
		if i < 5: q = p + d * L * .55 - x * r * .72 + V(0, S * r * .45, 0); tube('swim', [q, q - x * 5 - d * 1.5, q - x * 9.5 - d * 5 + V(0, S * 1.4, 0), q - x * 11 - d * 9 + V(0, S * 2, 0)], lambda t: (1.1 * (1 - t) + .2, 2.4 * sin(pi * (t * .8 + .15)) + .2), 'Belly', f'tail{i+1}', 8, 10, up=d)
p, d = TP[6], TD[6]; x = V(-d.z, 0, d.x); x = x if x.z > 0 or x.x < 0 else -x
for j, (yaw, long, wide, lift) in enumerate(((0, 27, 4.6, 1.4), (26, 29, 7, .4), (-26, 29, 7, .4), (50, 26, 7.4, -.8), (-50, 26, 7.4, -.8))):
	f = d * cos(radians(yaw)) + V(0, 1, 0) * sin(radians(yaw)); s = -d * sin(radians(yaw)) + V(0, 1, 0) * cos(radians(yaw)); rows = []
	for t in (i / 14 for i in range(15)):
		w = wide * (sin(pi * min(1, .16 + t * .8)) ** .7 if j else (1 - t) ** .6 * .9 + .05) * (1 if t < 1 else .72); rows.append([p + f * (long * t - (abs(k) ** 3) * 2.4 * t) + s * w * k + x * (lift + 1.8 * (1 - k * k) * (1 - t * .4) + .7 * math.exp(-(k / .16) ** 2) - t * t * 2.4 + .35 * sin(k * 15) * t) for k in (q / 8 for q in range(-8, 9))])
	bm = grid(rows, False); bm.faces.index_update(); finish('fan', bm, 'Prawn', 'tail7', 0, .8, two=lambda f, j=j: 'PrawnDark' if f.index // 16 > 11 or j == 0 else 'Prawn')

# ---------- Arms ----------
def pincer(M, bone_, size=1, gape=16, mats=('Prawn', 'PrawnDark')):
	"""a claw along M's X, its thumb on top"""
	T = lambda *q: M @ (V(*q) * size); n = M.to_3x3() @ V(0, 0, 1)
	tube('palm', [T(-3, 0, 0), T(2, 0, 0), T(8, 0, -.4), T(14, 0, -1.2), T(17, 0, -2)], lambda t: tuple(size * q for q in table([(0, 2.6, 2.4), (.25, 5.3, 4.1), (.6, 6.6, 4.7), (.85, 5.2, 4), (1, 3.4, 3)], t)), mats[0], bone_, 18, 14, up=n, sub=1)
	for g, up, L in ((-3.4, -1, 17), (2.6, 1, 16)):
		a = radians(gape if up > 0 else -4); D = lambda s, z: (15 + s * cos(a) - z * sin(a), 0, g + s * sin(a) + z * cos(a))
		tube('finger', [T(*D(-2, 0)), T(*D(4, up * 1.6)), T(*D(10, up * 1.5)), T(*D(L, -up * 1.4))], lambda t: tuple(size * q for q in (3 * (1 - t) ** .6 + .3, 2.5 * (1 - t) ** .6 + .3)), mats[1] if up > 0 else mats[0], bone_, 12, 14, up=n, sub=1)
		for k in range(4): s = 2.5 + k * 3; q = V(*D(s, -up * (1.3 - k * .28))); ball('nub', T(*q), size * (1.0 - k * .13), 'Belly', bone_, 8)
	for S in (1, -1): tube('spur', [T(1, S * 2.6, 3.4), T(4, S * 3.6, 6), T(7.5, S * 3.8, 7.6)], lambda t: size * (1.1 * (1 - t) + .1), mats[1], bone_, 6, 5)
for s, S in (('L', 1), ('R', -1)):
	a, e, w = SHO[s], ELB[s], WRI[s]; mid = lerp(e, w, .78)
	def aw(c, e=e, a=a, w=w, s=s): k = (c - e).dot(((w - e).normalized() - (a - e).normalized()).normalized()); up = smooth((k + 7) / 14); return {'upperarm.' + s: 1 - up, 'forearm.' + s: up}
	def bell(t, u=0): return table([(0, 8.4, 8.4), (.25, 8.8, 8.6), (.5, 9.2, 9), (.75, 11.6, 10.4), (1, 15, 12)], t)
	P = spline([a, lerp(a, e, .55) + V(-1, S * 1.5, 0), e, mid], 34); rows = []
	for i, (p, x, y, z) in enumerate(frames(P, V(0, 0, 1))):
		t = i / 34; r1, r2 = bell(t); row = []
		for k in range(40): u = 2 * pi * k / 40; hang = max(0, -cos(u)) * smooth((t - .5) / .5) * 10; f = 1 + .06 * sin(u * 5 + t * 5) * smooth(t * 1.5) + .05 * sin(u * 9) * smooth((t - .4) / .6); row.append(p + x * cos(u) * r1 * f + y * sin(u) * r2 * f - V(0, 0, hang))
		rows.append(row)
	bm = grid(rows); bm.faces.index_update(); finish('sleeve', bm, 'Cloth', aw, 0, 1.1, two=lambda f: 'Gold' if f.index // 40 in (31, 32) else 'Red' if f.index // 40 == 33 else 'Cloth')
	tube('arm', [lerp(e, w, .1), lerp(e, w, .5), lerp(e, w, .97)], lambda t: 4.6 + .9 * sin(pi * t) - .8 * t, 'PrawnDark', 'forearm.' + s, 14, 10, sub=1)
	for k in range(2): tube('armspine', [lerp(e, w, .8 + k * .13) + V(0, 0, 3), lerp(e, w, .86 + k * .13) + V(0, 0, 7)], lambda t: 1.2 * (1 - t) + .1, 'Prawn', 'forearm.' + s, 6)
def look(at, fwd, up): z = Vector(up); x = Vector(fwd).normalized(); z = (z - x * z.dot(x)).normalized(); y = z.cross(x); return Matrix.Translation(at) @ Matrix((x, y, z)).transposed().to_4x4()
pincer(look(WRI['L'], (.55, -.12, 1), (-1, 0, .4)), 'claw.L', 1.02, 20)			# raised in blessing
pincer(look(WRI['R'], (1, 0, .06), (0, -1, 0)), 'claw.R', .92, 22)					# closed round the staff
# The crozier: a dark staff whose head curls round a bell
X, Y = 33, -34
tube('staff', [(X, Y, 3), (X + .5, Y + .4, 50), (X - .3, Y, 100), (X, Y, 160), (X, Y, 176)], lambda t: 1.75 + .2 * sin(t * 40) + .5 * t, 'Wood', 'staff', 10, 50); tube('ferrule', [(X, Y, 0), (X, Y, 3), (X, Y, 9)], lambda t: .7 + 1.7 * t ** .5, 'Gold', 'staff', 10, 6)
for z in (70, 128, 168): ring('band', (X, Y, z), 2.5, (1, 1.4), 'Gold', 'staff', V(0, 0, 1), 20, 8)
tube('node', [(X, Y, 170), (X, Y, 173), (X, Y, 177), (X, Y, 181)], lambda t: table([(0, 2.2), (.3, 4.8), (.6, 4.6), (1, 2.3)], t)[0], 'Gold', 'staff', 8, 10)
curl = [V(X, Y, 180), V(X - .5, Y, 187)]; cx, cz = X + 12, 200
for i in range(34): k = i / 33; q = pi * 1.06 - k * pi * 2.72; r = 13.4 - 8.4 * k; curl.append(V(cx + cos(q) * r, Y, cz + 2 + sin(q) * r))
tube('crook', curl, lambda t: 2.7 - 1.5 * t, 'Pearl', 'staff', 10, 90, up=V(0, 1, 0), sub=0); ball('crookend', curl[-1], 1.9, 'Gold', 'staff', 14)
for i in range(6): k = i / 5; q = pi * 1.0 - k * pi * 1.15; c = V(cx + cos(q) * (13.2 - 3.4 * k), Y, cz + 2 + sin(q) * (13.2 - 3.4 * k)); o = V(cos(q), 0, sin(q)); tube('crocket', [c + o * 1.6, c + o * 4 + V(o.z, 0, -o.x) * -1, c + o * 6 + V(o.z, 0, -o.x) * -3], lambda t: 1.35 * (1 - t) + .15, 'Pearl', 'staff', 7, 6)
prof = [(0, .8), (1, 2.2), (3.5, 3.2), (7, 4), (9.5, 5.4), (10.2, 5)]; e = V(cx - 1.2, Y, cz - 5)
finish('bell', grid([[e + V(cos(u) * r, sin(u) * r, -d) for u in (2 * pi * k / 20 for k in range(20))] for d, r in prof], True, (True, False)), 'Gold', 'staff', 1, .5); ball('clapper', e - V(0, 0, 10), 1.5, 'Wood', 'staff', 10); tube('link', [e, e + V(0, 0, 5)], .5, 'Gold', 'staff', 6)

# ---------- Legs ----------
for s, S in (('L', 1), ('R', -1)):
	y = S * 9; k = HIP - THIGH
	tube('thigh', [(0, y, HIP + 3), (1, y, HIP - 10), (.6, y, k + 12), (0, y, k)], lambda t: table([(0, 6.5), (.2, 8.2), (.6, 6.8), (.88, 5), (.96, 5.4), (1, 4.4)], t)[0], 'PrawnDark', 'thigh.' + s, 18, 20, up=V(1, 0, 0), sub=1)
	ball('knee', (0, y, k), (4.6, 4.8, 4.6), 'Belly', 'shin.' + s, 16)
	tube('shin', [(0, y, k + 4), (1, y, k - 8), (-.6, y, 18), (0, y, 4)], lambda t: table([(0, 2.4), (.08, 5), (.16, 5.7), (.35, 5), (.8, 3.1), (.93, 3.5), (1, 2.6)], t)[0], 'Prawn', 'shin.' + s, 16, 24, up=V(1, 0, 0), sub=1)
	tube('kneecap', [(4.4, y, k - 5), (6.6, y, k + 1), (8, y, k + 7)], lambda t: (1.6 * (1 - t) + .15, 2.6 * (1 - t) + .15), 'PrawnDark', 'shin.' + s, 8, 7, sub=1)
	for i in range(3): tube('barb', [(-3.6 + i * .5, y, k - 9 - i * 7), (-7.4 + i * .8, y, k - 7 - i * 7)], lambda t: 1.1 * (1 - t) + .1, 'PrawnDark', 'shin.' + s, 6)
	ball('ankle', (0, y, 4.4), 3.3, 'Belly', 'foot.' + s, 14)
	for q, L in ((-24, 17), (0, 20), (24, 17), (180, 9)): u = radians(q + S * 4); d = V(cos(u), sin(u), 0); o = V(0, y, 0); tube('toe', [o + V(0, 0, 4.6), o + d * L * .4 + V(0, 0, 5.4), o + d * L * .8 + V(0, 0, 2.6), o + d * L + V(0, 0, .3)], lambda t: 2.7 * (1 - t) ** .7 + .25, 'PrawnDark', 'foot.' + s, 9, 10, sub=1)

# ---------- One mesh on one skeleton ----------
bpy.ops.object.select_all(action='DESELECT')
for o in PARTS: o.select_set(True)
bpy.context.view_layer.objects.active = PARTS[0]; bpy.ops.object.join(); BODY = bpy.context.view_layer.objects.active; BODY.name = BODY.data.name = 'Shrimp'
m = BODY.modifiers.new('Less', 'DECIMATE'); m.ratio = .5; bpy.ops.object.modifier_apply(modifier='Less')
arm = bpy.data.armatures.new('ShrimpSkeleton'); RIG = bpy.data.objects.new('ShrimpRig', arm); SC.collection.objects.link(RIG); bpy.context.view_layer.objects.active = RIG; bpy.ops.object.mode_set(mode='EDIT')
for n, (p, a, b) in BONES.items():
	e = arm.edit_bones.new(n); e.head, e.tail = a / 100, b / 100
	if p: e.parent = arm.edit_bones[p]
	f = (b - a).normalized(); e.align_roll(V(1, 0, 0) if abs(f.x) < .8 else V(0, 0, 1))
bpy.ops.object.mode_set(mode='OBJECT'); BODY.parent = RIG; m = BODY.modifiers.new('Rig', 'ARMATURE'); m.object = RIG
missing = {g.name for g in BODY.vertex_groups} - set(BONES); loose = sum(1 for v in BODY.data.vertices if abs(sum(g.weight for g in v.groups) - 1) > .02)
print('SHRIMP', len(BODY.data.vertices), 'verts', sum(len(p.vertices) - 2 for p in BODY.data.polygons), 'tris', len(BONES), 'bones; unknown groups', missing, '; vertices without full weight', loose)

# ---------- Movement ----------
def turn(name, axis, deg):
	"""turns a bone round one of the fighter's own axes, whichever way the bone lies"""
	b = RIG.pose.bones[name]; M = b.bone.matrix_local.to_3x3(); b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = b.rotation_quaternion @ (M.inverted() @ Matrix.Rotation(radians(deg), 3, axis) @ M).to_quaternion()
def rest():
	for b in RIG.pose.bones: b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = (1, 0, 0, 0); b.location = (0, 0, 0)
def lift(cm):
	b = RIG.pose.bones['body']; b.location = b.bone.matrix_local.to_3x3().inverted() @ V(0, 0, cm / 100)
def leg(s, X, Z, toe, lean, bob):	# the same knees as KneeStep in EvoScene.cpp. Turning about Y tips forward when positive here
	Z += 19 * sin(radians(toe)); drop = HIP + bob - Z; r = min((THIGH + SHIN) * .998, max(24, math.hypot(X, drop)))
	th = degrees(math.atan2(X, drop) + math.acos((THIGH**2 + r*r - SHIN**2) / (2 * THIGH * r))); kn = degrees(math.acos((THIGH**2 + SHIN**2 - r*r) / (2 * THIGH * SHIN))) - 180
	turn('thigh.' + s, 'Y', -(th + lean)); turn('shin.' + s, 'Y', -kn); turn('foot.' + s, 'Y', toe + th + kn)
def run(k):
	ph = 2 * pi * k; lean = 13; bob = -5.5 - 3 * cos(ph * 2); down, per = .75, .03; half = down / per; lift(bob); turn('body', 'Y', lean); turn('body', 'Z', 5 * sin(ph)); turn('chest', 'Z', -9 * sin(ph)); turn('chest', 'Y', 4 + 1.5 * cos(ph * 2)); turn('head', 'Y', -lean - 1 - 2.5 * cos(ph * 2 - .6)); turn('head', 'Z', 4 * sin(ph))
	for s, o in (('L', 0), ('R', pi)):
		u = math.remainder(ph + o, 2 * pi)
		if abs(u) <= down: x, z, toe = -u / per, 4, 26 * max(0, u / down - .6) / .4
		else:
			q = (u - down if u > 0 else u + 2 * pi - down) / (2 * pi - 2 * down); q2, q3 = q * q, q ** 3; x = half * (6 * q2 - 4 * q3 - 1) - 85 * (q3 - 2 * q2 + q) - 130 * (q3 - q2); z = 4 + 30 * sin(pi * q ** .85) ** 1.3; toe = (26 + 30 * sin(pi * min(1, q * 1.4))) * (1 - q2 * (3 - 2 * q))
		leg(s, x - 9, z, toe, lean, bob)
	turn('upperarm.L', 'Y', 18 * sin(ph) + 6); turn('forearm.L', 'Y', 10 * sin(ph - .5)); turn('upperarm.R', 'Y', -9 * sin(ph) + 4); turn('forearm.R', 'Y', 6 + 3 * cos(ph * 2)); turn('staff', 'Y', 26 + 3 * sin(ph))
	for i in range(7): turn(f'tail{i+1}', 'Y', (5 if i else 9) + 3.6 * sin(ph * 2 - i * .75)); turn(f'tail{i+1}', 'Z', 3.6 * sin(ph - i * .55))
	for i, (n, u) in enumerate(SK): flap(n, u, 9 * max(0, -cos(u)) + 8 * max(0, cos(u)) + 5 * sin(ph * 2 - 1 + u), 10)
	for s in 'LR':
		for i in range(3): turn(f'feeler{i+1}.{s}', 'Y', -7 - 4 * sin(ph * 2 - i * .8))
def flap(n, u, out, back=0):	# swings a piece of the hem away from the legs, and all of it backward
	ax = V(-sin(u), cos(u), 0); b = RIG.pose.bones[n]; M = b.bone.matrix_local.to_3x3(); b.rotation_quaternion = b.rotation_quaternion @ (M.inverted() @ Matrix.Rotation(radians(-out), 3, ax) @ Matrix.Rotation(radians(back), 3, 'Y') @ M).to_quaternion()
def idle(k):
	ph = 2 * pi * k; lift(-.7 + .7 * sin(ph)); bob = -.7 + .7 * sin(ph)
	for s, x in (('L', 3), ('R', -4)): leg(s, x, 4, 0, 0, bob)
	turn('chest', 'Y', 1.2 * sin(ph)); turn('head', 'Y', 3 + 1.6 * sin(ph - .7)); turn('head', 'Z', 3 * sin(ph)); turn('upperarm.L', 'Y', 1.5 * sin(ph - .4)); turn('forearm.L', 'Y', -2 * sin(ph - .8)); turn('claw.L', 'Y', 4 * sin(ph - 1.2)); turn('upperarm.R', 'Y', -1.2 * sin(ph))
	for i in range(7): turn(f'tail{i+1}', 'Y', 1.6 * sin(ph - i * .6)); turn(f'tail{i+1}', 'Z', 2.4 * sin(ph - i * .5))
	for i, (n, u) in enumerate(SK): flap(n, u, 1.4 * sin(ph * 2 + u))
	for s, o in (('L', 0), ('R', .8)):
		for i in range(3): turn(f'feeler{i+1}.{s}', 'Y', 3 * sin(ph - i * .7 + o)); turn(f'feeler{i+1}.{s}', 'Z', 2.4 * sin(ph * 2 - i + o))
SC.render.fps = 30; RIG.animation_data_create()
for name, f, N in (('Idle', idle, 90), ('Run', run, 12)):	# a stride is 209 cm, 12 frames of it at 525 cm a second
	act = bpy.data.actions.new(name); act.use_fake_user = True; RIG.animation_data.action = act
	for i in range(N + 1):
		rest(); f((i % N) / N)
		for b in RIG.pose.bones:
			b.keyframe_insert('rotation_quaternion', frame=i)
			if b.name == 'body': b.keyframe_insert('location', frame=i)
	act.use_frame_range = True; act.frame_start, act.frame_end = 0, N; act.use_cyclic = True
	tr = RIG.animation_data.nla_tracks.new(); tr.name = name; tr.strips.new(name, 0, act); tr.mute = True; RIG.animation_data.action = None
rest()

# ---------- Textures ----------
bpy.ops.object.select_all(action='DESELECT'); BODY.select_set(True); bpy.context.view_layer.objects.active = BODY
if BAKE:
	bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=radians(62), island_margin=.0012); bpy.ops.object.mode_set(mode='OBJECT')
	SC.render.engine = 'CYCLES'; SC.cycles.device = 'CPU'; SC.render.bake.margin = 6; img = {}
	for kind, samples in (('Color', 6), ('ORM', 1), ('Normal', 1)):
		im = bpy.data.images.new('Shrimp_' + kind, 4096, 4096); im.colorspace_settings.name = 'sRGB' if kind == 'Color' else 'Non-Color'; img[kind] = im; SC.cycles.samples = samples
		for d in MATS.values():
			T = d['m'].node_tree; N = T.nodes; out = next(n for n in N if n.type == 'OUTPUT_MATERIAL'); t = N.new('ShaderNodeTexImage'); t.image = im; N.active = t; e = N.get('BakeE') or N.new('ShaderNodeEmission'); e.name = 'BakeE'
			if kind == 'Color': T.links.new(d['col'], e.inputs[0]); T.links.new(e.outputs[0], out.inputs[0])
			elif kind == 'ORM':	# glTF order: green is roughness, blue is metal
				c = N.new('ShaderNodeCombineColor'); c.inputs[0].default_value = 1; c.inputs[2].default_value = d['metal']; T.links.new(d['ro'], c.inputs[1]); T.links.new(c.outputs[0], e.inputs[0])
			else: T.links.new(next(n for n in N if n.type == 'BSDF_PRINCIPLED').outputs[0], out.inputs[0])
		bpy.ops.object.bake(type='NORMAL' if kind == 'Normal' else 'EMIT'); im.filepath_raw = f'{OUT}/Shrimp_{kind}.png'; im.file_format = 'PNG'; im.save(); print('baked', kind, flush=True)
	m = bpy.data.materials.new('Shrimp'); m.use_nodes = True; T = m.node_tree; b = next(n for n in T.nodes if n.type == 'BSDF_PRINCIPLED'); tex = {}
	for k in img: tex[k] = T.nodes.new('ShaderNodeTexImage'); tex[k].image = img[k]
	T.links.new(tex['Color'].outputs[0], b.inputs['Base Color']); s = T.nodes.new('ShaderNodeSeparateColor'); T.links.new(tex['ORM'].outputs[0], s.inputs[0]); T.links.new(s.outputs[1], b.inputs['Roughness']); T.links.new(s.outputs[2], b.inputs['Metallic'])
	n = T.nodes.new('ShaderNodeNormalMap'); T.links.new(tex['Normal'].outputs[0], n.inputs[1]); T.links.new(n.outputs[0], b.inputs['Normal'])
	BODY.data.materials.clear(); BODY.data.materials.append(m)
	for p in BODY.data.polygons: p.material_index = 0
bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/Shrimp.blend')
if BAKE:
	for t in RIG.animation_data.nla_tracks: t.mute = False
	RIG.select_set(True)
	bpy.ops.export_scene.gltf(filepath=f'{OUT}/Shrimp.glb', use_selection=True, export_animation_mode='NLA_TRACKS', export_image_format='JPEG', export_jpeg_quality=88)
