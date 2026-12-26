# Shared pieces for building the fighters in Blender: materials, shapes, a dressed human body, movement, textures and export.
# Z is up, X is forward, Y is the fighter's left. Sizes are in cm and become metres in the file.
import bpy, bmesh, math, random, sys
from math import sin, cos, pi, radians, degrees, exp
from mathutils import Vector, Matrix, noise
random.seed(4); bpy.ops.wm.read_factory_settings(use_empty=True); SC = bpy.context.scene; PARTS = []; BONES = {}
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
def material(name, base, dark, rough, metal=0, scale=14, bump=.25, dust=.35, speck=None, glow=0, pattern=None, cracks=None, speckat=(.6, .68)):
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
	if speck: col = mixc(ramp(noise_(scale * (7 if not metal else 1.6), 2 if not metal else 8), *speckat, (0, 0, 0), (.6, .6, .6)), col, speck)
	ao = N.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .07; ao.samples = 12
	col = mixc(ramp(ao.outputs['AO'], .25, .9, (1, 1, 1), (0, 0, 0)), col, tuple(c * .22 for c in dark))
	edge = ramp(fr.outputs['Pointiness'], .515, .56, (0, 0, 0), (.55, .55, .55)); col = mixc(edge, col, tuple(min(1, c * 1.5 + .06) for c in base))
	sep = N.new('ShaderNodeSeparateXYZ'); L.new(fr.outputs['Normal'], sep.inputs[0]); mul = N.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; L.new(sep.outputs[2], mul.inputs[0]); L.new(noise_(9, 8, .7), mul.inputs[1])
	col = mixc(ramp(mul.outputs[0], .3, .6, (0, 0, 0), (dust,) * 3), col, hexc('A89E98'))	# ash settles on what faces up
	ro = ramp(noise_(scale * 1.7), .3, .7, (max(.05, rough - .13),) * 3, (min(1, rough + .15),) * 3)
	bp = N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = bump; bp.inputs['Distance'].default_value = .006; L.new(noise_(scale * 5, 6, .65), bp.inputs['Height'])
	last = bp
	if pattern == 'mail':
		vo = N.new('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = 105; vo.inputs['Randomness'].default_value = .25; L.new(geo.outputs['Object'], vo.inputs['Vector']); h = ramp(vo.outputs['Distance'], .12, .5, (1, 1, 1), (0, 0, 0)); b2 = N.new('ShaderNodeBump'); b2.inputs['Strength'].default_value = .9; b2.inputs['Distance'].default_value = .004; L.new(h, b2.inputs['Height']); L.new(bp.outputs[0], b2.inputs['Normal']); last = b2; col = mixc(ramp(vo.outputs['Distance'], .3, .58, (0, 0, 0), (.9,) * 3), col, tuple(c * .25 for c in dark))
	elif pattern:	# mail: rings in rows. weave: threads. fur: strands that hang down. quilt: stitched diamonds
		wv = []
		for d in {'mail': ((1, 1, 1), (1, 1, -1)), 'weave': ((1, 1, 0), (0, 0, 1)), 'fur': ((1, 1, .12),), 'quilt': ((1, 1, 1), (1, 1, -1))}[pattern]:
			mp = N.new('ShaderNodeVectorMath'); mp.operation = 'DOT_PRODUCT'; mp.inputs[1].default_value = d; L.new(geo.outputs['Object'], mp.inputs[0])
			k = N.new('ShaderNodeMath'); k.operation = 'MULTIPLY'; k.inputs[1].default_value = {'mail': 460, 'weave': 700, 'fur': 520, 'quilt': 75}[pattern]; L.new(mp.outputs['Value'], k.inputs[0])
			if pattern == 'fur': j = N.new('ShaderNodeMath'); j.operation = 'MULTIPLY_ADD'; j.inputs[1].default_value = 22; L.new(noise_(11), j.inputs[0]); L.new(k.outputs[0], j.inputs[2]); k = j
			s = N.new('ShaderNodeMath'); s.operation = 'SINE'; L.new(k.outputs[0], s.inputs[0]); a = N.new('ShaderNodeMath'); a.operation = 'ABSOLUTE'; L.new(s.outputs[0], a.inputs[0]); wv.append(a.outputs[0])
		h = wv[0]
		if len(wv) > 1: x = N.new('ShaderNodeMath'); x.operation = 'MULTIPLY' if pattern == 'mail' else 'MINIMUM'; L.new(wv[0], x.inputs[0]); L.new(wv[1], x.inputs[1]); h = x.outputs[0]
		b2 = N.new('ShaderNodeBump'); b2.inputs['Strength'].default_value = {'mail': 1, 'weave': .25, 'fur': .5, 'quilt': .8}[pattern]; b2.inputs['Distance'].default_value = .004; L.new(h, b2.inputs['Height']); L.new(bp.outputs[0], b2.inputs['Normal']); last = b2
		if pattern in ('mail', 'fur'): col = mixc(ramp(h, .08, .5, (.85,) * 3 if pattern == 'mail' else (.5,) * 3, (0, 0, 0)), col, tuple(c * .3 for c in dark))
	em = None
	if cracks:	# fire under the skin
		vo = N.new('ShaderNodeTexVoronoi'); vo.feature = 'DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value = cracks[1]; wob = N.new('ShaderNodeVectorMath'); wob.operation = 'ADD'; wn = N.new('ShaderNodeTexNoise'); wn.inputs['Scale'].default_value = 16; sc = N.new('ShaderNodeVectorMath'); sc.operation = 'SCALE'; sc.inputs['Scale'].default_value = .06
		L.new(geo.outputs['Object'], wn.inputs['Vector']); L.new(wn.outputs[1], sc.inputs[0]); L.new(geo.outputs['Object'], wob.inputs[0]); L.new(sc.outputs[0], wob.inputs[1]); L.new(wob.outputs[0], vo.inputs['Vector'])
		line = ramp(vo.outputs['Distance'], .0, cracks[2], (1, 1, 1), (0, 0, 0)); gate = ramp(noise_(5, 2), .46, .56, (0, 0, 0), (1, 1, 1)); line = mixc(1.0, line, gate, 'MULTIPLY'); em = mixc(line, (0, 0, 0), cracks[0]); L.new(em, b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = cracks[3]; col = mixc(line, col, tuple(c * .2 for c in dark))
	L.new(last.outputs[0], b.inputs['Normal']); L.new(col, b.inputs['Base Color']); L.new(ro, b.inputs['Roughness']); b.inputs['Metallic'].default_value = metal
	if glow: b.inputs['Emission Color'].default_value = (*base, 1); b.inputs['Emission Strength'].default_value = glow
	MATS[name] = dict(m=m, col=col, ro=ro, metal=metal, em=em, glow=(base, glow) if glow else (None, cracks[3]) if cracks else None); return m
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
		w = {bone: 1} if isinstance(bone, str) else bone if isinstance(bone, dict) else bone(v.co * 100)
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

# ---------- Everyday materials ----------
def common():
	h = hexc
	material('Steel', h('85868B'), h('45464D'), .4, 1, scale=9, bump=.45, dust=.12, speck=h('6B4433'), speckat=(.56, .64)); material('Edge', h('B4B4B6'), h('6A6A70'), .3, 1, scale=9, bump=.3, dust=.08)
	material('SteelDark', h('55565E'), h('26272E'), .42, 1, scale=9, bump=.3, dust=.1, speck=h('4A3830'))
	material('Rust', h('80756A'), h('4A3A32'), .55, 1, scale=9, bump=.5, dust=.1, speck=h('83452A'), speckat=(.5, .6))
	material('Bronze', h('85703F'), h('46371F'), .44, 1, scale=9, bump=.35, dust=.1, speck=h('55482E'))
	material('Gold', h('B48F4C'), h('6A4A20'), .38, 1, bump=.25, dust=.06)
	material('Mail', h('75777E'), h('303238'), .45, 1, bump=.1, dust=0, pattern='mail')
	material('Leather', h('66452F'), h('33211A'), .6, bump=.5, dust=.12); material('LeatherDark', h('3A2B25'), h('1C1513'), .6, bump=.5, dust=.1); material('LeatherGrey', h('4A443F'), h('24201F'), .65, bump=.5, dust=.12)
	material('Linen', h('A79C88'), h('665C4E'), .95, scale=9, bump=.5, dust=.1, pattern='weave'); material('Rag', h('6E6050'), h('3A3129'), .95, scale=9, bump=.6, dust=.15, pattern='weave')
	material('Red', h('64191B'), h('330B0E'), .9, scale=9, bump=.45, dust=.08, pattern='weave'); material('Wine', h('4C1822'), h('250B12'), .9, scale=9, bump=.45, dust=.08, pattern='weave')
	material('Black', h('25232A'), h('100F14'), .85, scale=9, bump=.4, dust=.08); material('Void', h('060507'), h('020203'), .95, bump=0, dust=0)
	material('Skin', h('B98A6E'), h('8C5A46'), .52, scale=11, bump=.12, dust=.05, speck=h('A06650')); material('SkinPale', h('CBB9AC'), h('9B8583'), .5, scale=11, bump=.1, dust=.03); material('Bone', h('D9CBA9'), h('927C58'), .6, scale=16, bump=.35, dust=.05)
	material('HairDark', h('2C211C'), h('120D0B'), .55, bump=.2, dust=.04); material('White', h('B9B0A4'), h('8F857A'), .3, bump=.03, dust=0); material('Wood', h('5A4231'), h('2C201A'), .7, bump=.7, dust=.1); material('Rope', h('8C7650'), h('4E3F2A'), .9, bump=.5, dust=.05)
def lit(name, col, power=2.2): material(name, hexc(col), tuple(c * .8 for c in hexc(col)), .4, bump=0, dust=0, glow=power)

# ---------- A body to dress ----------
def side(s): return 1 if s[0] == 'L' else -1
class Body: pass
H = Body()
def body(hip=94, knee=50, ankle=9, hipw=11.5, sho=147, shw=21, neck=157, bulk=1, table_=None, elbow=None, wrist=None, scale=1, headtop=182):
	"""Makes the skeleton. elbow and wrist: {'L': (x, y, z), 'R': ...} with y counted outward."""
	H.hip, H.knee, H.ankle, H.hipw, H.sho, H.shw, H.neck, H.scale, H.headtop = hip, knee, ankle, hipw, sho, shw, neck, scale, headtop; b = bulk; k = (sho - hip) / 53
	H.table = table_ or [(-40, 15 * b, 21 * b, 0), (40, 14 * b, 20 * b, 0), (84, 12.5 * b, 18.5 * b, 0), (94, 12.6 * b, 18.2 * b, 0), (94 + 12 * k, 11.4 * b, 15.8 * b, .4), (94 + 24 * k, 12 * b, 16.4 * b, .8), (94 + 36 * k, 13.6 * b, 19 * b, 1), (94 + 45 * k, 13.2 * b, 20 * b, .6), (94 + 53 * k, 11 * b, 17.5 * b, -.6), (94 + 58 * k, 8.4 * b, 11 * b, -1), (94 + 62 * k, 7, 7.4, -.6), (94 + 70 * k, 6.4, 6.6, .6)]
	if not table_: H.table = [(z + hip - 94, a, c, x) for z, a, c, x in H.table]
	bone_('root', None, (0, 0, 0), (12, 0, 0)); bone_('body', 'root', (0, 0, hip), (0, 0, hip + 16)); bone_('chest', 'body', (0, 0, hip + 16), (0, 0, sho)); bone_('head', 'chest', (0, 0, neck), (2, 0, neck + 18)); H.S, H.E, H.W = {}, {}, {}
	for s, S in (('L', 1), ('R', -1)):
		e = (elbow or {}).get(s, (-3, shw + 9, sho - 29)); w = (wrist or {}).get(s, (7, shw + 13, sho - 53)); H.S[s] = V(-1, S * shw, sho); H.E[s] = V(e[0], S * e[1], e[2]); H.W[s] = V(w[0], S * w[1], w[2])
		bone_('thigh.' + s, 'body', (0, S * hipw, hip), (0, S * hipw, knee)); bone_('shin.' + s, 'thigh.' + s, (0, S * hipw, knee), (0, S * hipw, ankle)); bone_('foot.' + s, 'shin.' + s, (0, S * hipw, ankle), (15, S * hipw, 3))
		bone_('upperarm.' + s, 'chest', H.S[s], H.E[s]); bone_('forearm.' + s, 'upperarm.' + s, H.E[s], H.W[s]); bone_('hand.' + s, 'forearm.' + s, H.W[s], H.W[s] + (H.W[s] - H.E[s]).normalized() * 9)
	for i, u in enumerate((60, 120, 162, 198, 240, 300)): bone_(f'sway{i}', 'body', on(radians(u), hip - 6, 3), on(radians(u), 34, 6))
def bone_(name, parent, a, b): BONES[name] = (parent, Vector(a), Vector(b))
def on(u, z, out=0):	# a point on the body, out cm above it. u is the angle from straight ahead, toward its left
	a, b, x = table(H.table, z); c, s = cos(u), sin(u); p = 2.35; r = (abs(c) ** p + abs(s) ** p) ** (-1 / p); return V(x + c * r * a + c * out, s * r * b + s * out, z)
def bw(c):	# trunk: hips below, chest above, and shoulders a little with the arms
	k = smooth((c.z - H.hip - 8) / 18); return {'body': 1 - k, 'chest': k}
SWAY = [radians(u) for u in (60, 120, 162, 198, 240, 300)]
def hw(top=None, bottom=36, hard=1):	# cloth that hangs: its lower part follows the six sway bones
	def f(c):
		t = H.hip - 4 if top is None else top; k = smooth((t - c.z) / (t - bottom)) * hard
		if k <= 0: return bw(c)
		u = math.atan2(c.y, c.x) % (2 * pi); w = {f'sway{i}': max(0, 1 - abs(math.remainder(u - q, 2 * pi)) / radians(62)) ** 1.5 for i, q in enumerate(SWAY)}; t = sum(w.values()); w = {n: x / t * k for n, x in w.items()}
		for n, x in bw(c).items(): w[n] = w.get(n, 0) + x * (1 - k)
		return w
	return f
def wear(name, u0, u1, z0, z1, mat, out=1, trim=None, thick=1, nu=None, nz=14, bone=None, shape=None, fold=0, folds=11, flare=0, torn=0, edge=1, seed=0, sides=True, sub=0, ends=None):
	"""something worn: a sheet laid on the body between two angles in degrees and two heights. z0, z1, out may be functions of the angle, or (angle, height). flare pushes it out below the hips, fold ripples it, torn rags the hem, trim edges it."""
	a, b = radians(u0), radians(u1); full = abs(u1 - u0) >= 359.9; nu = nu or max(6, int(abs(u1 - u0) / 4.5)); f = lambda q, u: q(degrees(u)) if callable(q) else q; rows = []
	for j in range(nz + 1):
		row = []
		for i in range(nu if full else nu + 1):
			t = i / nu; lo0 = f(z0, a + (b - a) * t) - torn * max(0, noise.noise(V(t * nu * .33, seed, 3)) + .25 * noise.noise(V(t * nu * .9, seed, 9))) * 1.6; hi = f(z1, a + (b - a) * t); lo0 = max(lo0, 7 + 1.5 * sin(t * nu)) if torn else lo0; z = lerp(lo0, hi, j / nz); q0, q1 = ends(z) if ends else (0, 0); u = lerp(a + radians(q0), b + radians(q1), t)
			o = out(degrees(u), z) if callable(out) else out; k = smooth((hi - z) / max(12, hi - lo0)); low = smooth((H.hip + 4 - z) / 70); o += flare * low + fold * k * (sin(u * folds + 1.3 * sin(u * 3 + seed)) + .5 * sin(u * folds * .53 + seed) + .4 * noise.noise(V(u * 4, z * .04, seed)))
			if shape: o += shape(degrees(u), z)
			row.append(on(u, z, o))
		rows.append(row)
	bm = grid(rows, full); bm.faces.index_update(); w = nu
	def two(q): i, j = q.index % w, q.index // w; return trim if j < edge or j >= nz - edge or (sides and not full and (i < edge or i >= nu - edge)) else mat
	return finish(name, bm, mat, bone or bw, sub, thick, two=two if trim else None)
def limb(a, b, t0, t1, rad, mat, bone, trim=None, keel=0, face=None, n=16, steps=10, thick=0, cap=False, sub=0, arc=None):
	"""a tube round part of a bone. rad(t) or rows (t, r) or (t, up, side). keel raises a ridge toward face"""
	face = face or V(1, 0, 0); P = [lerp(a, b, lerp(t0, t1, i / steps)) for i in range(steps + 1)]; R = rad if callable(rad) else (lambda t: (lambda q: q if len(q) > 1 else q[0])(table(rad, t)))
	return tube('limb', P, R, mat, bone, n, up=face, cap=(cap, cap), sub=sub, thick=thick, shape=(lambda u, t: 1 + keel * exp(-(math.remainder(u, 2 * pi) / .3) ** 2)) if keel else None, two=(lambda f, n=n, s=steps: trim if f.index // n in (0, s - 1) else mat) if trim else None)
_finish = finish
def finish(name, bm, mat, bone, sub=0, thick=0, flat=False, two=None): bm.faces.index_update(); return _finish(name, bm, mat, bone, sub, thick, flat, two)
def rivet(at, r=.7, mat='Steel', bone='chest'): return ball('rivet', at, r, mat, bone, 8)
def box(name, M, size, mat, bone, bevel=.6, taper=1):
	bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); sx, sy, sz = size
	for v in bm.verts: k = taper if v.co.z > 0 else 1; v.co = V(v.co.x * sx * k, v.co.y * sy * k, v.co.z * sz)
	bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(size) * .45), segments=2, affect='EDGES', profile=.6); bm.transform(M); bm.transform(Matrix.Scale(.01, 4)); return finish(name, bm, mat, bone)
def look(at, fwd, up=(0, 0, 1)): z = Vector(up); x = Vector(fwd).normalized(); z = z - x * z.dot(x); z = (z if z.length > .01 else V(1, 0, 0) - x * x.x).normalized(); y = z.cross(x); return Matrix.Translation(at) @ Matrix((x, y, z)).transposed().to_4x4()
def chain(P, mat='SteelDark', bone='chest', r=1.5, w=.42):
	L = sum((b - a).length for a, b in zip(P, P[1:])); n = max(2, int(L / (r * 1.55))); C = spline(P, n) if not callable(P) else P
	for i, (p, x, y, z) in enumerate(frames(C)):
		s = x if i % 2 else y; ring_(p, z * r, s * r * .66, w, mat, bone)
def ring_(at, A, B, w, mat, bone, n=10, m=5):	# a link: an oval with two half axes
	N_ = A.cross(B).normalized(); rows = []
	for i in range(n + 1): u = 2 * pi * i / n; c = at + A * cos(u) + B * sin(u); d = (A.normalized() * cos(u) + B.normalized() * sin(u)); rows.append([c + d * cos(q) * w + N_ * sin(q) * w for q in (2 * pi * k / m for k in range(m))])
	bm = grid(rows); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); return finish('link', bm, mat, bone)
def ribbon(P, w, mat, bone, trim=None, thick=.8, steps=30, normal=None, bulge=.3, wfn=None):
	"""a strap through points, lying flat on the body"""
	C = spline(P, steps); rows = []
	for i, p in enumerate(C):
		t = (C[min(i + 1, steps)] - C[max(i - 1, 0)]).normalized(); n = normal(p) if normal else V(p.x, p.y * .75, 0).normalized(); s = t.cross(n).normalized(); ww = w * (wfn(i / steps) if wfn else 1); rows.append([p + s * ww * k + n * bulge * (1 - k * k) for k in (-1, -.8, 0, .8, 1)])
	return finish('strap', grid(rows, False), mat, bone, 0, thick, two=(lambda f: trim if f.index % 4 in (0, 3) else mat) if trim else None)
def strap(U, w=2.6, mat='Leather', out=2.6, trim=None, bone=None, steps=30): return ribbon([on(radians(u), z, out) for u, z in U], w, mat, bone or bw, trim, steps=steps)
def buckle(p, n, size=3.4, mat='Steel', bone='body', up=V(0, 0, 1)):
	s = n.cross(up).normalized(); ring('buckle', p, (size, size * .8), (.55, .6), mat, bone, n, 24, 6); tube('pin', [p - s * size, p + n * .5, p + s * size], .4, mat, bone, 5)
def belt(z, w=2.7, mat='Leather', out=3.2, tilt=0, buck='Steel', bone='body', trim=None):
	wear('belt', 0, 360, lambda u: z - w + tilt * sin(radians(u)), lambda u: z + w + tilt * sin(radians(u)), mat, out, trim, .9, 60, 4, bone, shape=lambda u, q: .25)
	if buck: p = on(0, z, out + 1.1); buckle(p, V(1, 0, 0), 3.8, buck, bone)
def pouch(u, z, size=(4.5, 8, 8), mat='Leather', out=4.6, bone='body'):
	p = on(radians(u), z, out); n = V(p.x, p.y, 0).normalized(); M = look(p, n); box('pouch', M, size, mat, bone, 1.4, .92); box('flap', look(p + n * .5 + V(0, 0, size[2] * .28), n), (size[0] + .6, size[1] + .7, size[2] * .5), 'LeatherDark', bone, 1); rivet(p + n * (size[0] / 2 + 1.1) + V(0, 0, size[2] * .1), .7, 'Steel', bone)

# ---------- Armour ----------
def suit(mat='LeatherDark', top=None): wear('under', 0, 360, H.hip - 14, top or H.neck + 4, mat, 0, None, 0, 48, 22)
def neckskin(mat): wear('neck', 0, 360, H.sho - 1, H.neck + 5, mat, .35, None, 0, 40, 8, 'chest')
def breast(mat='Steel', trim=None, out=1.6, low=None, top=None, back=True, ridge=1.6, belly=0, sub=0):
	low = low or H.hip + 9; top = top or H.sho + 1
	def z1(u): q = abs(math.remainder(u, 360)); return top - 9 * smooth((38 - q) / 38) - 13 * smooth((q - 48) / 30)
	def sh(u, z): q = abs(math.remainder(u, 360)); k = smooth((z - low) / 8) * smooth((top + 2 - z) / 14); mid = (low + top) / 2; return ridge * exp(-(q / 9) ** 2) * k + 2.2 * exp(-((q - 24) / 22) ** 2) * exp(-((z - mid - 10) / 11) ** 2) + belly * exp(-(q / 48) ** 2) * exp(-((z - low - 11) / 15) ** 2) + 1.2 * smooth((low + 4 - z) / 4)
	wear('breast', -84, 84, low, z1, mat, out, trim, 1.1, 48, 22, 'chest', sh, sub=sub)
	if back: wear('backplate', 88, 272, low, lambda u: top - 2 - 13 * smooth((abs(u - 180) - 45) / 35), mat, out, trim, 1.1, 40, 18, 'chest', lambda u, z: 1.2 * exp(-((abs(u - 180) - 28) / 18) ** 2) * exp(-((z - H.sho + 16) / 12) ** 2) + 1.2 * smooth((low + 4 - z) / 4))
def gorget(mat='Steel', trim=None, rows=3, high=None):
	z = H.neck - 3
	for i in range(rows): k = i / max(1, rows - 1); r = lerp(15.5, 8.6, k ** .8); a = z - 6 + i * 3.4; tube('gorget', [(-.6, 0, a - 2.2), (-.4, 0, a + .6), (0, 0, a + 3), (.4, 0, a + 4.6)], lambda t, r=r: (r * (1 - .13 * t), r * (1.12 - .2 * t)), mat, 'chest', 32, 6, up=V(1, 0, 0), cap=(False, False), thick=.8, two=(lambda f: trim if f.index // 32 in (0, 5) else mat) if trim else None)
def mailcollar(): wear('mailcollar', 0, 360, H.sho - 7, H.neck + 3, 'Mail', 2.2, None, 1, 48, 8, 'chest', lambda u, z: 1.6 * smooth((H.neck - z) / 10))
def pauldron(s, mat='Steel', trim=None, size=1, lames=4, spikes=0, flare=1, bone=None):
	S = side(s); a, e = H.S[s], H.E[s]; d = (e - a).normalized(); o = V(0, S, 0); o = (o - d * o.dot(d)).normalized(); f = V(1, 0, 0); f = (f - d * f.dot(d)).normalized(); c = a - o * 1.5 + V(0, 0, .5); r = 11.5 * size; rows = []	# the cop: a dome over the shoulder
	for j in range(11):
		q = radians(8 + 92 * j / 10); row = []
		for i in range(23): w = radians(-122 + 244 * i / 22); g = r * (1 + .1 * flare * smooth((j - 7) / 3)) * (1 + .045 * exp(-(w / .16) ** 2)); row.append(c + (-d) * cos(q) * g * .78 + (o * cos(w) + f * sin(w)) * sin(q) * g + o * 1.6)
		rows.append(row)
	B = bone or (lambda p: {'upperarm.' + s: .62, 'chest': .38}); n = 22; finish('cop', grid(rows, False, ), mat, B, 0, 1, two=(lambda f: trim if f.index // n >= 9 or f.index % n in (0, 21) else mat) if trim else None)
	for k in range(lames):
		rows = []; t0 = 1 + k * 4.6 * size
		for j in range(5):
			g = (r + .5 - k * .85 * size) * (1 + .035 * flare * j) ; row = []
			for i in range(19): w = radians(-108 + 216 * i / 18); row.append(c + d * (t0 + j * 1.75 * size - 1.3 * exp(-(w / .7) ** 2) * -1) + (o * cos(w) + f * sin(w)) * g * (1 + .04 * exp(-(w / .16) ** 2)) + o * (1.6 - k * .4))
			rows.append(row)
		finish('lame', grid(rows, False), mat, 'upperarm.' + s, 0, .8, two=(lambda f: trim if f.index // 18 >= 3 else mat) if trim else None)
		for w in (-80, 80): rivet(c + d * (t0 + 3 * size) + (o * cos(radians(w)) + f * sin(radians(w))) * (r + .6 - k * .85) + o * (1.4 - k * .4), .65, trim or mat, 'upperarm.' + s)
	for i in range(spikes): w = radians(lerp(-65, 65, i / max(1, spikes - 1))); q = c + (-d) * r * .48 + (o * cos(w) + f * sin(w)) * r * .82 + o * 1.6; n_ = (q - c).normalized(); tube('spike', [q - n_, q + n_ * 6 * size], lambda t: 2 * size * (1 - t) + .12, mat, B, 8)
def arm(s, sleeve='LeatherDark', r=1, full=True):	# the arm under everything
	a, e, w = H.S[s], H.E[s], H.W[s]
	def aw(c): k = (c - e).dot(((w - e).normalized() - (a - e).normalized()).normalized()); up = smooth((k + 6) / 12); return {'upperarm.' + s: 1 - up, 'forearm.' + s: up}
	return tube('arm', [lerp(a, e, -.06), lerp(a, e, .45) , e, lerp(e, w, .45), lerp(e, w, 1.02)], lambda t: r * table([(0, 6.4), (.14, 7.2), (.3, 6.4), (.5, 5), (.64, 5.4), (.85, 4), (1, 3.2)], t)[0], sleeve, aw, 16, 30, shape=lambda u, t: 1 + .035 * sin(t * 60 + 2 * sin(u)))
def vambrace(s, mat='Steel', trim=None, cop=True, r=1, wing=True):
	a, e, w = H.S[s], H.E[s], H.W[s]; S = side(s); out = V(-.35, S, 0).normalized()
	limb(e, w, .2, .96, [(0, 7.4 * r), (.12, 6.7 * r), (.5, 5.8 * r), (.85, 4.7 * r), (1, 5.4 * r)], mat, 'forearm.' + s, trim, .1, out, 20, 14, .8)
	if cop:
		n = (out + V(-.5, 0, 0)).normalized(); ball('elbow', e, (6.6 * r, 6.6 * r, 6.4 * r), mat, 'forearm.' + s, 18)
		if wing: M = look(e, out); rows = [[M @ (V(5.5 + 2.4 * sin(pi * t), cos(q) * 6.6 * r * t, sin(q) * 7.6 * r * t)) for q in (2 * pi * i / 20 for i in range(20))] for t in (.12, .4, .75, 1)]; finish('wing', grid(rows, True, (True, False)), mat, 'forearm.' + s, 0, .7, two=(lambda f: trim if 40 <= f.index < 60 else mat) if trim else None)
def hand(s, mat='SteelDark', grip=None, open_=False, r=1, plate=None, claws=None):
	"""a fist round a line called grip, or an easy open hand. Returns the middle of the grip"""
	w = H.W[s]; S = side(s); x = (w - H.E[s]).normalized(); g = Vector(grip).normalized() if grip else V(1, 0, .15).normalized(); g = (g - x * g.dot(x)).normalized(); y = g.cross(x) * -S; B = 'hand.' + s; T = lambda a, b, c: w + (x * a + y * b + g * c) * r	# y goes out of the palm
	tube('palm', [T(-1, 0, 0), T(3, -.3, 0), T(7, -.4, 0), T(9.6, 0, 0)], lambda t: tuple(r * q for q in table([(0, 2.5, 2.9), (.35, 2.4, 4), (.8, 2.2, 4.4), (1, 1.5, 3.8)], t)), mat, B, 14, 10, up=y, sub=0)
	if plate: rows = [[T(1 + 8.4 * i / 5, -2.5 - .8 * (1 - (k / 4) ** 2), k * (1 + .02 * i)) for k in (-4, -2.6, 0, 2.6, 4)] for i in range(6)]; finish('handplate', grid(rows, False), plate, B, 1, .6)
	for i in range(4):
		z = 3.2 - i * 2.15; L = (1, 1.08, 1.02, .86)[i]; m = plate or mat
		P = [T(8, -.6, z), T(12 * L ** .5, -.2, z), T(15.4 * L, 1.2, z * .98), T(18.2 * L, 3.6, z * .95)] if open_ else [T(8, -.8, z), T(11.6 * L, -.2, z), T(12.4 * L, 3.2, z), T(9.4, 4.8, z), T(7.2, 3.6, z)]
		tube('finger', P, lambda t: r * (1.35 - .35 * t + .12 * abs(sin(t * 9))), m, B, 8, 14)
		if claws: d = (P[-1] - P[-2]).normalized(); tube('claw', [P[-1] - d * .6, P[-1] + d * 2 + y * .2, P[-1] + d * 4 + y * 1], lambda t: r * (1.05 * (1 - t) + .08), claws, B, 7, 5)
	P = [T(2, .8, 3.4), T(5, 2.6, 5.2), T(8, 3.6, 4.6), T(10, 4.4, 2.8)] if open_ else [T(2, .8, 3.4), T(4.8, 3, 4.6), T(8, 5.4, 3.2), T(10, 5.8, 1)]; tube('thumb', P, lambda t: r * (1.6 - .5 * t), plate or mat, B, 8, 10); return T(8.6, 2.1, 0), g
def leg(s, mat='LeatherDark', r=1):
	S = side(s); y = S * H.hipw; h, k, a = H.hip, H.knee, H.ankle
	def lw(c): u = smooth((k + 5 - c.z) / 10); return {'thigh.' + s: 1 - u, 'shin.' + s: u}
	tube('leg', [(0, y * .96, h + 3), (1, y, lerp(h, k, .4)), (.6, y, k), (-1.4, y, lerp(k, a, .35)), (0, y, a - 1)], lambda t: r * table([(0, 9.6), (.12, 9.8), (.35, 8.2), (.5, 6.3), (.66, 6.6), (.85, 4.6), (1, 4.2)], t)[0], mat, lw, 18, 34, up=V(1, 0, 0), shape=lambda u, t: 1 + .03 * sin(t * 46 + 2 * sin(u)) * smooth(t * 3))
def greave(s, mat='Steel', trim=None, cuisse=True, knee=True, r=1, spike=0, low=.98):
	S = side(s); y = S * H.hipw; A, K, F = V(0, y, H.hip), V(.6, y, H.knee), V(0, y, H.ankle); f = V(1, S * .18, 0).normalized()
	if cuisse: limb(A, K, .3, .86, [(0, 10.6 * r), (.5, 9.4 * r), (.9, 8 * r), (1, 8.6 * r)], mat, 'thigh.' + s, trim, .06, f, 22, 10, .9)
	limb(K, F, .12, low, [(0, 8 * r), (.1, 7.3 * r), (.35, 7.5 * r), (.8, 5.5 * r), (.95, 5.5 * r), (1, 6.2 * r)], mat, 'shin.' + s, trim, .1, f, 22, 16, .9)
	if knee:
		B = 'shin.' + s; rows = []
		for j in range(9): q = radians(-62 + 124 * j / 8); rows.append([K + V(0, 0, 1) * sin(q) * 8.4 * r + (f * cos(w) + V(-f.y, f.x, 0) * sin(w)) * (9.4 * r * cos(q) ** .6 + 1.2 * exp(-(w / .2) ** 2)) for w in (radians(-100 + 200 * i / 16) for i in range(17))])
		finish('knee', grid(rows, False), mat, B, 0, .9, two=(lambda f_: trim if f_.index // 16 in (0, 7) else mat) if trim else None)
		o = V(0, S, 0); M = look(K + V(-.5, 0, 0), o); rows = [[M @ V(8.6 * r + 1.4 * sin(pi * t), cos(q) * 6.4 * r * t, sin(q) * 7 * r * t) for q in (2 * pi * i / 18 for i in range(18))] for t in (.15, .5, .85, 1)]; finish('fan', grid(rows, True, (True, False)), mat, B, 0, .7, two=(lambda f_: trim if 36 <= f_.index < 54 else mat) if trim else None)
		if spike: tube('kneespike', [K + f * 9, K + f * (9 + spike) + V(0, 0, 1)], lambda t: 2.2 * (1 - t) + .1, mat, B, 8)
def foot(s, mat='LeatherDark', plate=None, r=1, trim=None, long=1, heel=True):
	S = side(s); y = S * H.hipw; B = 'foot.' + s; yaw = S * .3; T = lambda x, yy, z: V((x * cos(yaw) - yy * sin(yaw)) * r, y + (x * sin(yaw) + yy * cos(yaw)) * r, z * (H.ankle / 9)); rows = []
	for i in range(19):
		t = i / 18; x = lerp(-7.5, 20.5 * long, t); h, w = table([(0, 5, 2.2), (.08, 9.5, 4), (.25, 12.4, 4.6), (.42, 10.4, 4.7), (.62, 7, 5.3), (.82, 5, 5), (.95, 3.6, 3.4), (1, 2.2, 1.4)], t); base = 1.4 if heel and .34 < t < .5 else 0; rows.append([T(x, sin(u) * w, max(base, h / 2 + cos(u) * h / 2 * (1.12 if cos(u) < 0 else 1))) for u in (2 * pi * k / 18 for k in range(18))])
	finish('foot', grid(rows, True, (True, True)), mat, B, 0)
	if heel:
		sole = [[T(lerp(-7.9, 20.9 * long, t), k * (table([(0, 2.6), (.08, 4.3), (.25, 4.9), (.42, 4.9), (.62, 5.6), (.82, 5.3), (.95, 3.7), (1, 1.6)], t)[0]), z + (1.2 if .34 < t < .5 and z < 1 else 0)) for z, k in ((0, 1), (1.5, 1.02), (1.5, -1.02), (0, -1))] for t in (i / 18 for i in range(19))]; finish('sole', grid(sole, True, (True, True)), 'LeatherDark' if mat != 'LeatherDark' else 'Black', B)
		for t0 in (.36, .5): tube('crease', [T(lerp(-7.5, 20.5 * long, t0 + .02 * sin(u * 3)), sin(u) * 5.2, 5.6 + cos(u) * (7.2 - 9 * (t0 - .3))) for u in (radians(-80 + 160 * k / 10) for k in range(11))], .55, mat, B, 6, 14)
	if plate:
		for i in range(5): t0 = .36 + i * .125; rows = [[(lambda h, w: T(lerp(-7.5, 20.5 * long, t) , sin(u) * (w + .8 + .5 * q), h / 2 + cos(u) * (h / 2 + .9 + .5 * q)))(*table([(0, 5, 2.2), (.08, 9.5, 4), (.25, 12.4, 4.6), (.42, 10.4, 4.7), (.62, 7, 5.3), (.82, 5, 5), (.95, 3.6, 3.4), (1.02, 1.6, 1)], t)) for u in (radians(-96 + 192 * k / 14) for k in range(15))] for q, t in ((1, t0 - .03), (.5, t0 + .05), (0, t0 + .14))]; finish('sabaton', grid(rows, False), plate, B, 0, .6, two=(lambda f: trim if f.index < 14 else plate) if trim else None)
def tassets(mat='Steel', trim=None, rows=4, u=(16, 84), long=26, out=3.4, flare=5):	# hip plates in overlapping rows
	top = H.hip + 9
	for S in (1, -1):
		for i in range(rows): z = top - i * long / rows; wear('tasset', S * u[0], S * u[1], z - long / rows - 1.8, z + 1, mat, out + .9 * i, trim, .8, 14, 4, hw(H.hip + 2, H.hip - 40, .7), lambda q, zz, z=z: 1.0 * smooth((z - zz) / (long / rows)), flare=flare)
def fauld(mat='Steel', trim=None, n=3, step=4.6, out=2.4): 
	for i in range(n): z = H.hip + 11 - i * step; wear('fauld', 0, 360, z - step - 1.4, z + .8, mat, out + i * .9, trim, .8, 60, 3, 'body', lambda u, q, z=z: .8 * smooth((z - q) / step))
def skirt(mat, long=40, u=(0, 360), out=1.6, flare=6, fold=1.1, torn=5, trim=None, top=None, seed=0, thick=.9, folds=11, nz=22): return wear('skirt', u[0], u[1], (H.hip + 4 if top is None else top) - long, H.hip + 4 if top is None else top, mat, out, trim, thick, None, nz, hw(), fold=fold, folds=folds, flare=flare, torn=torn, seed=seed)
def tabard(mat, w=22, long=52, out=4.4, torn=7, trim=None, back=False, seed=1, fold=.7): c = 180 if back else 0; return wear('tabard', c - w, c + w, H.hip + 4 - long, H.hip + 6, mat, out, trim, .9, 22, 26, hw(), fold=fold, folds=16, flare=5, torn=torn, seed=seed)
def cape(mat, low=16, u=(96, 264), top=None, out=4, flare=9, torn=8, trim=None, fold=2.2, seed=2, lining=None):
	top = top or H.sho + 2; r = wear('cape', u[0], u[1], low, top, mat, lambda q, z: out + 3 * smooth((H.sho - z) / 30), trim, 1, 64, 36, hw(H.sho - 14, low + 10), fold=fold, folds=12, flare=flare, torn=torn, seed=seed)
	if lining: wear('lining', u[0] + 1, u[1] - 1, low + 4, top - 1, lining, lambda q, z: out - 1.3 + 3 * smooth((H.sho - z) / 30), None, 0, 64, 30, hw(H.sho - 14, low + 10), fold=fold, folds=12, flare=flare, seed=seed)
	return r
def coat(mat, trim='LeatherDark', low=30, open_=20, flare=9, torn=0, out=2.2, lapel=None, top=None, split=True, fold=1.1):
	top = top or H.sho + 2; z1 = lambda u: top - 13 * smooth((abs(math.remainder(u, 360)) - 55) / 22) * smooth((128 - abs(math.remainder(u, 360))) / 20) - 6 * smooth((30 - abs(math.remainder(u, 360))) / 20); wear('coat', open_, 360 - open_, low, z1, mat, out, trim, 1.1, 92, 46, hw(None, low + 8), fold=fold, folds=9, flare=flare, torn=torn, ends=lambda z: (16 * smooth((H.hip + 4 - z) / 60), -16 * smooth((H.hip + 4 - z) / 60)))
	if lapel:
		for S in (1, -1): rows = [[on(radians(S * (open_ + a)), z, out + 1.6 + b) for a, b in ((-2, 0), (6 * k, 1), (13 * k, 1.1), (17 * k, .2))] for z, k in ((lerp(H.hip + 14, H.sho - 2, i / 12), .25 + .95 * sin(pi * min(1, .1 + .72 * i / 12))) for i in range(13))]; finish('lapel', grid(rows, False), lapel, 'chest', 1, .8)
def standcollar(mat, high=9, open_=34, trim=None, out=3.2, lean=3):
	z = H.neck - 5; wear('collar', open_, 360 - open_, z, lambda u: z + high + 2 * sin(radians(u / 2)) ** 2, mat, lambda u, q: out + lean * (q - z) / high, trim, 1, 40, 7, 'chest')
def scarf(mat, rows=4, r=14, z=None, bone='chest', rise=1.9):	# loose folds, wide at the bottom and dropping at the front
	z = z or H.neck - 8
	for i in range(rows):
		q = random.uniform(0, 6); k = i / max(1, rows - 1); R_ = r - 4.6 * k ** .8; tilt = random.uniform(1.5, 3.5) * (1 - .4 * k); roll = random.uniform(-1.6, 1.6)
		pts = [V(.8 + cos(u) * (R_ + .9 * sin(u * 3 + q)), sin(u) * (R_ * 1.12 + .8 * sin(u * 2 + q)), z + i * rise - tilt * cos(u) + roll * sin(u) + .5 * sin(u * 4 + q)) for u in (pi + 2 * pi * k_ / 44 for k_ in range(45))]
		tube('scarf', pts, lambda t: (2.6 + .7 * sin(t * 19 + q) + .4 * sin(t * 47), 2.2 + .5 * sin(t * 23 + q)), mat, bone, 12, 60, shape=lambda u, t: 1 + .13 * sin(u * 5 + t * 14 + q))
def wraps(a, b, r0, r1, mat, bone, n=9, w=1.1):	# bandages round a limb
	for i in range(n): t = (i + .5) / n; c = lerp(a, b, t); d = (b - a).normalized(); r = lerp(r0, r1, t) + random.uniform(0, .5); ring('wrap', c, r, (.42, w * 1.75 + random.uniform(0, .6)), mat, bone, (d + V(random.uniform(-.22, .22), random.uniform(-.22, .22), 0)).normalized(), 18, 6)

# ---------- Heads ----------
def head(mat='Skin', kind='man', at=None, size=1, eye='White', iris='Void', lid=None, brow='HairDark', bumps=(), glow=None, hide=False, stern=1):
	"""kind: man, skull, mask or ape. The middle of the face is X. Returns a function from head space to cm"""
	z0 = (at or H.neck + 3); T = lambda x, y, z: V(1.5 + x * size, y * size, z0 + z * size); H.face = T; H.fs = size
	if kind == 'ape': shape = [(-2, 5, 5, 6), (1, 9, 6.5, 7.4), (5, 11.5, 7.5, 7.8), (9, 11.4, 8.6, 8), (12.5, 9.6, 9, 8.4), (15.5, 9.8, 9.4, 8.6), (19, 8.2, 9.2, 7.8), (23, 5, 7, 5.4), (26, 1, 2.5, 1.4)]
	else: shape = [(-1, 4, 4.6, 4.4), (.6, 7.8, 5.4, 5.2), (3, 8.6, 6.6, 6.2), (6, 8.5, 8, 6.9), (9.5, 8.3, 9.2, 7.3), (12.5, 8.4, 9.8, 7.6), (16, 8.6, 10, 7.8), (19.5, 8, 9.4, 7.2), (22.5, 5.4, 7, 5.2), (24.3, .8, 1.6, 1)]
	if kind == 'skull': shape = [(-1, 4.6, 3, 3.6), (.8, 7.4, 3.6, 4.6), (3, 7.8, 4, 5), (6, 7.6, 6, 5.8), (9.5, 7.8, 9, 7), (12.5, 8.2, 10, 7.6), (16, 8.7, 10.4, 8), (19.5, 8.1, 9.8, 7.5), (22.5, 5.4, 7.4, 5.4), (24.3, .8, 1.6, 1)]
	F = dict(man=[(0, 7.6, 1.15, 1.9, 1.9), (0, 5.9, 1.35, .9, 1.5), (1.4, 5.5, .8, .7, .6), (0, 10.2, .8, 2, .8), (3.1, 10.2, 1.7, 1.15, -1.55), (0, 12.6, 5, .9, .65), (3, 12.3, 1.8, .7, .6), (0, 3.7, 2, .42, .75), (0, 2.4, 1.7, .5, .8), (0, 3.05, 2.3, .28, -.35), (0, .3, 2.1, 1.3, .8), (4.7, 7.4, 1.6, 1.4, .65), (3.4, 4.5, 1, 1.8, -.4)],
		mask=[(0, 7.8, .85, 2.2, 1.7), (0, 6.2, 1, .8, 1), (0, 10.4, .7, 2.2, .7), (2.9, 10, 1.6, .9, -1.0), (0, 12.4, 5, 1, .25), (0, 3.9, 1.3, .4, .6), (0, 2.8, 1.1, .45, .65), (0, .5, 1.7, 1.2, .5), (4.2, 7.2, 1.8, 1.8, .5)],
		skull=[(3.1, 10, 2, 1.75, -4.4), (0, 6.6, .95, 1.5, -3), (0, 8.8, .8, .9, .7), (0, 12.8, 5, .8, 1.1), (5.4, 7.6, 1.5, 1, 1.5), (4.6, 4.6, 1.6, 1.7, -1.8), (0, 3.3, 2.8, 1.5, .7), (0, .2, 2.2, 1, .8), (6, 13, 1.4, 2.4, -.6)],
		ape=[(0, 5, 4.6, 3.4, 4.2), (0, 8.6, 2.4, .9, 1.2), (1.4, 8.4, .8, .6, -1), (0, 5.2, 4.2, .4, -.8), (0, 3, 3, 1, .6), (0, 13.6, 6, 1.1, 2.4), (3.1, 11.6, 1.5, 1.1, -1.6), (5.6, 9, 1.6, 1.6, .6)])[kind] + list(bumps)
	rows = []; M_ = 72
	for j in range(65):
		z = lerp(shape[0][0], shape[-1][0], j / 64); f, b, w = table(shape, z); row = []
		for i in range(M_):
			u = 2 * pi * i / M_; c, s = cos(u), sin(u); p = 2.15; r = (abs(c) ** p + abs(s) ** p) ** (-1 / p); x = c * r * (f if c > 0 else b); y = s * r * w
			if c > 0: k = smooth(c * 2.6); x += k * sum(a * (exp(-((abs(y) - y0) / sy) ** 2) if y0 else exp(-(y / sy) ** 2)) * exp(-((z - zz) / sz) ** 2) for y0, zz, sy, sz, a in F)
			row.append(T(x, y, z))
		rows.append(row)
	two = None
	if kind == 'man': MATS.get('Lip') or material('Lip', tuple(c * .72 for c in hexc('A8604E')), hexc('6E3A32'), .45, bump=.05, dust=0)
	bm = grid(rows, True, (True, True)); bm.faces.index_update(); ob = finish('head', bm, mat, 'head', 0)
	for S in (1, -1):
		if kind in ('man', 'ape', 'mask'):
			ex, ez = (7.0, 10.05) if kind != 'ape' else (8.4, 11.5); c = T(ex, S * 3.1, ez); r = 1.24 * size
			if kind == 'mask': continue
			ball('eye', c, r, glow or eye, 'head', 14)
			if not glow: ball('iris', c + V(r * .62, -S * .12, 0), r * .52, iris, 'head', 10)
			L = lid or mat; ball('lid', c, r * 1.16, L, 'head', 14, Matrix.Rotation(radians(9 * S * stern), 3, 'X') @ Matrix.Rotation(radians(17 + 2 * stern), 3, 'Y'), .34); ball('lidlow', c, r * 1.12, L, 'head', 14, Matrix.Rotation(pi, 3, 'X') @ Matrix.Rotation(radians(15), 3, 'Y'), .5)
			if brow and kind == 'man': tube('brow', [T(9.3, S * 1.2, 11.9 - .5 * stern), T(9.3, S * 3.2, 12.7), T(7.8, S * 5.5, 12.2)], lambda t: (.55 * (1 - .6 * t), .5), brow, 'head', 7, 8)
			if kind == 'man' or kind == 'ape': ball('ear', T(-.6, S * 7.6, 8.6), (1.7 * size, .8 * size, 2.7 * size), mat, 'head', 12)
		elif kind == 'skull':
			c = T(6, S * 3.1, 10); ball('socket', c, (1.4 * size, 1.75 * size, 1.6 * size), 'Void', 'head', 12)
			if glow: ball('ember', c + V(1.1, 0, 0), .95 * size, glow, 'head', 12)
	if kind == 'skull':
		ball('nose', T(6.3, 0, 6.6), (.8 * size, .8 * size, 1.3 * size), 'Void', 'head', 10); MATS.get('Teeth') or material('Teeth', hexc('CFC09A'), hexc('83704E'), .45, bump=.1, dust=0)
		for i in range(8):
			y = (i - 3.5) * .98; x = 9.2 - (y / 3.6) ** 2 * 1.7
			for zz, d in ((4.15, 1), (2.45, -1)): tube('tooth', [T(x - .3, y, zz + d * .9), T(x, y, zz), T(x - .1, y, zz - d * .75)], lambda t: size * .47 * (1 - .25 * t), 'Teeth', 'head', 6)
	return T
def locks(P, n, mat, r=.9, bone='head', steps=8, spread=.6, seed=1):
	"""strands of hair. P(k) gives the points of strand k, 0 to 1"""
	rnd = random.Random(seed)
	for i in range(n): pts = [Vector(p) + V(rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-1, 1)) * spread * (q / 3) for q, p in enumerate(P(i / max(1, n - 1), rnd))]; rr = r * rnd.uniform(.75, 1.25); tube('lock', pts, lambda t: (rr * (1 - t) ** .6 + .08, rr * .7 * (1 - t) ** .6 + .06), mat, bone, 6, steps)
def mane(mat='HairDark', n=70, long=16, r=1.2, u=(75, 285), z=13, seed=6, out=1.5, wave=1.5):	# hair that falls from under a hat, round the sides and back
	T = H.face
	def P(k, q): a = radians(q.uniform(*u)); c, s = cos(a), sin(a); z0 = z + q.uniform(-2, 3); L = long * q.uniform(.7, 1.1); return T(c * 8.6 - 1, s * 7.4, z0), T(c * (9.6 + out) - 1, s * (8.2 + out), z0 - L * .3), T(c * (9.8 + out + q.uniform(0, wave)) - 1, s * (8.4 + out + q.uniform(0, wave)), z0 - L * .7), T(c * (9 + out) - 1, s * (7.8 + out), z0 - L)
	locks(P, n, mat, r, seed=seed)
def beard(mat='HairDark', long=9, n=130, r=1.05, full=True):
	T = H.face
	def P(k, q): a = lerp(-1, 1, k); row = q.random(); y = a * 6.5; x = 8.9 - (abs(a) ** 2.2) * 6.6 - row * 1.4; z = 2.4 + abs(a) ** 1.7 * 6.4 - row * 3.6; L = long * (1 - .55 * abs(a)) * (.7 + .5 * q.random()); return T(x, y, z), T(x + 1.1, y * 1.03, z - L * .35), T(x + .9, y * .85, z - L * .72), T(x - .2, y * .6, z - L)
	locks(P, n, mat, r, seed=3)
	for S in (1, -1): locks(lambda k, q: (T(9.8, S * .5, 4.9), T(9.9, S * (1.6 + k), 4.5 - k * .4), T(8.8, S * (3 + k), 3.1 - k), T(7.6, S * (3.7 + k * .5), .8 - k * 2)), 6, mat, .62, seed=5)
def hair(mat='HairDark', n=150, long=10, r=1.2, up=0, seed=2, line=26, sides=0):	# combed back from the hairline. up makes it stand
	T = H.face; m, rad = (-.8, 0, 12.6), (9.5, 7.9, 11.4)
	def put(p, k): q = [(p[i] - m[i]) / rad[i] for i in range(3)]; l = max(.01, math.sqrt(sum(x * x for x in q))); return p if l > k else [m[i] + (p[i] - m[i]) * k / l for i in range(3)]
	def P(k, q):
		a = q.uniform(-pi, pi); e0 = lerp(line + 6 * cos(a * 5), sides, smooth((abs(a) - .55) / .5)) if abs(a) < 1.8 else -8; e = radians(e0 + (92 - e0) * q.random() ** 1.5); p = [m[0] + cos(a) * cos(e) * rad[0], m[1] + sin(a) * cos(e) * rad[1], m[2] + sin(e) * rad[2]]; L = long * q.uniform(.65, 1.1); f = up * max(0, sin(e)); out = [put(p, .97)]
		for s in (1, 2, 3): p = put([p[0] - L * .3, p[1] * 1.02, p[2] + L * (.34 * f - .05 * s)], 1.03 + .05 * s * (1 + 2 * f)); out.append(p)
		return [T(*x) for x in out]
	locks(P, n, mat, r, seed=seed, spread=.35)
def hood(mat, trim=None, out=1.6, deep=4, point=3):
	T = H.face; rows = []
	for j in range(19):
		t = j / 18; row = []; x = lerp(8 + deep, -13 - point, t); r = table([(0, 11, 9.6), (.1, 11.2, 10), (.45, 11.4, 10.6), (.75, 9.6, 9.4), (.92, 5.6, 6), (1, .6, 1)], t); 
		for i in range(41): a = radians(-142 + 284 * i / 40); f = 1 + .03 * sin(a * 7 + t * 6) + .05 * exp(-(a / .12) ** 2); z = 12 + cos(a) * (r[0] + out) * f + (1.6 * (1 - t) if cos(a) > .7 else 0) - 3.5 * t * t; row.append(T(x - (1.4 * (1 - cos(a))) * (1 - t) - 2.4 * (1 - t) * max(0, -cos(a)), sin(a) * (r[1] + out) * f, z))
		rows.append(row)
	finish('hood', grid(rows, False), mat, 'head', 0, 1, two=(lambda f: trim if f.index < 40 else mat) if trim else None)
def brim(at, r0, r1, mat, curl=0, droop=1.5, side=1.12, thick=.8, trim=None, bend=None, n=56):
	"""a hat's brim: at is its middle in cm. curl lifts the sides, bend(angle) gives cm of lift at the edge"""
	rows = []
	for j in range(9): t = j / 8; r = lerp(r0, r1, t); rows.append([at + V(cos(u) * r, sin(u) * r * side, -droop * t * t * (cos(u) if cos(u) > 0 else -.4 * cos(u)) + curl * t ** 2.2 * sin(u) ** 4 + (bend(u) * t ** 1.8 if bend else 0) + .35 * sin(u * 5 + 1) * t) for u in (2 * pi * i / n for i in range(n))])
	return finish('brim', grid(rows), mat, 'head', 0, thick, two=(lambda f: trim if f.index // n == 7 else mat) if trim else None)
def crown_(at, rows, mat, side=1.08, n=40, dent=0, cap=True, thick=0, shape=None):	# the round of a hat or helm. rows: height, radius
	z = [r[0] for r in rows]; N = 20; return finish('crown', grid([[at + V(cos(u) * r * (1 + (shape(u, q) if shape else 0)), sin(u) * r * side * (1 + (shape(u, q) if shape else 0)), q - (dent * exp(-(sin(u) / .35) ** 2) if q > z[-1] - .5 and dent else 0)) for u in (2 * pi * i / n for i in range(n))] for q, r in ((q, table(rows, q)[0]) for q in (lerp(z[0], z[-1], j / N) for j in range(N + 1)))], True, (False, cap)), mat, 'head', 0, thick)
def circlet(at, r, mat, points=8, high=9, gem=None, side=1.1, band=2.6, bone='head', cross=False):
	ring('band', at, (r * side, r), (.7, band * .5), mat, bone, V(0, 0, 1), 48, 6)
	for k in (-1, 1): ring('rim', at + V(0, 0, k * band * .5), (r * side + .3, r + .3), .5, mat, bone, V(0, 0, 1), 48, 6)
	for i in range(points):
		u = 2 * pi * i / points; o = V(cos(u), sin(u) * side, 0); s = V(-sin(u), cos(u), 0); h = high * (1.25 if i == 0 else 1 if i % 2 == 0 else .62); p = at + V(cos(u) * r, sin(u) * r * side, band * .4); rows = [[p + s * w * k + V(0, 0, h * t) + o * (1.4 * t * t + d) for k, d in ((-1, 0), (0, .5), (1, 0), (0, -.5))] for t, w in ((0, r * pi / points * .8), (.3, r * pi / points * .42), (.62, r * pi / points * .5), (1, .1))]; finish('point', grid(rows, True, (True, True)), mat, bone); ball('tip', p + V(0, 0, h) + o * 1.4, .75, mat, bone, 8)
		if gem and i % 2 == 0: ball('gem', p + o * 1 + V(0, 0, h * .42), (1, 1.1, 1.5), gem, bone, 10)

def smallskull(at, fwd, size, mat='Bone', bone='chest', glow=None, up=(0, 0, 1)):	# worn as an ornament. size is its height
	M = look(at, fwd, up); k = size / 10; R3 = M.to_3x3(); ball('cran', M @ V(-1 * k, 0, 1.6 * k), (4.6 * k, 3.7 * k, 4 * k), mat, bone, 16, R3); ball('jaw', M @ V(1.6 * k, 0, -2.6 * k), (2.4 * k, 2.3 * k, 2.6 * k), mat, bone, 12, R3); ball('snout', M @ V(3.4 * k, 0, -3.4 * k), (.8 * k, 1.9 * k, 1.2 * k), 'LeatherDark' if mat != 'Bone' else 'HairDark', bone, 8, R3)
	for S in (1, -1): ball('socket', M @ V(2.5 * k, S * 1.55 * k, .5 * k), (1.1 * k, 1.05 * k, 1.05 * k), glow or 'Void', bone, 10, R3); ball('cheek', M @ V(1.8 * k, S * 2.6 * k, -.9 * k), (1.2 * k, .7 * k, .6 * k), mat, bone, 8, R3)
	ball('nose', M @ V(3.4 * k, 0, -1.1 * k), (.6 * k, .5 * k, .8 * k), 'Void', bone, 8, R3)
	for i in range(5): ball('tooth', M @ V(4 * k, (i - 2) * .72 * k, -3.3 * k), (.4 * k, .3 * k, .7 * k), mat, bone, 6, R3)
def halo(at, r, mat, spikes=16, long=9, bone='head', arc=(0, 360), skip=0, big=2, rings=2):
	A = [radians(lerp(arc[0], arc[1], i / 60)) for i in range(61)]; n = V(1, 0, 0)
	for k in range(rings): tube('halo', [at + V(0, sin(a), cos(a)) * (r - k * 4.2) for a in A], .95 - k * .25, mat, bone, 8, 90)
	for i in range(spikes):
		a = radians(lerp(arc[0], arc[1], i / spikes if arc[1] - arc[0] > 359 else i / (spikes - 1))); d = V(0, sin(a), cos(a)); L = long * (1.75 if i % 4 == 0 else 1 if i % 2 == 0 else .62); tube('ray', [at + d * (r - 4.6), at + d * r, at + d * (r + L)], lambda t: 1.25 * (1 - max(0, t - .35) / .65) + .1, mat, bone, 6, 8); ball('bead', at + d * r, 1.5, mat, bone, 8)
def candle(at, h, flame, bone, r=1.3, wax='Bone', cup='Bronze'): tube('candle', [at, at + V(0, 0, h)], r, wax, bone, 8, 3); lathe(look(at, (0, 0, 1)), bone, [(-2, .5), (-.8, r * 1.8), (.4, r * 2)], cup, 12, 0); tube('flame', [at + V(0, 0, h), at + V(0, 0, h + 1.6 * r), at + V(.3, 0, h + 5.4 * r)], lambda t: r * (.35 + 1.1 * sin(pi * min(1, t * 1.25)) * (1 - t)) + .03, flame, bone, 8, 10)
def lantern(at, size, mat, light, bone):	# hangs from at
	k = size / 10; top = at - V(0, 0, 3 * k); ring_(at - V(0, 0, 1.4 * k), V(0, 1.4 * k, 0), V(0, 0, 1.6 * k), .3 * k, mat, bone); M = look(top, (0, 0, -1), (1, 0, 0)); lathe(M, bone, [(0, .6 * k), (.8 * k, 1.2 * k), (2.4 * k, 3.9 * k), (3 * k, 4.1 * k)], mat, 6, 0); lathe(M, bone, [(3 * k, 2.6 * k), (6 * k, 3 * k), (10 * k, 2.2 * k)], light, 6, 0); lathe(M, bone, [(10 * k, 3 * k), (11 * k, 2.8 * k), (12.6 * k, 1 * k), (14 * k, .2 * k)], mat, 6, 0)
	for i in range(6): u = 2 * pi * i / 6; tube('bar', [M @ V(3 * k, cos(u) * 3.6 * k, sin(u) * 3.6 * k), M @ V(6 * k, cos(u) * 3.6 * k, sin(u) * 3.6 * k), M @ V(10.4 * k, cos(u) * 2.8 * k, sin(u) * 2.8 * k)], .32 * k, mat, bone, 5, 6)
def scrolls(mat, out, spots, bone='chest', r=.42, size=5):	# engraving: curls laid on a plate. spots: angle, height, way it curls
	for u, z, w in spots: tube('scroll', [on(radians(u + w * cos(q) * (1 - q / 11) * size * 1.7), z + sin(q) * (1 - q / 11) * size, out) for q in (i * .42 for i in range(24))], lambda t: r * (1.2 - .7 * t), mat, bone, 5, 40)
def chevrons(mat, out, zs, w=58, dip=9, bone='chest', r=.4):
	for z in zs: tube('line', [on(radians(u), z - dip * (1 - abs(u) / w), out) for u in (lerp(-w, w, i / 16) for i in range(17))], r, mat, bone, 5, 32)
def ribs(mat, n=8, top=135, step=4, bone='chest', r=(.95, 1.35), depth=.6):
	for S in (1, -1):
		for i in range(n): z = top - i * step; tube('rib', [on(radians(S * 172), z + 5, depth), on(radians(S * 110), z + 4, depth + .5), on(radians(S * 52), z, depth + .8), on(radians(S * (9 + max(0, i - 4) * 9)), z + 1.8 - i * .5, depth + .6)], lambda t: r, mat, bone, 8, 18)
		tube('collarbone', [on(0, top + 8, depth), on(radians(S * 40), top + 11, depth + 1), H.S['L' if S > 0 else 'R'] + V(1, 0, 3)], 1.4, mat, bone, 8, 8)
	tube('sternum', [on(0, top + 9, depth), on(0, top - 4, depth + .5), on(0, top - 18, depth)], lambda t: (.9, 1.9), mat, bone, 8, 8)
def bonearm(s, mat='Bone'):	# upper arm bone, elbow, and the two bones below
	a, e, w = H.S[s], H.E[s], H.W[s]; f = lambda t: 1.5 + 1.1 * (2 * t - 1) ** 4; tube('humerus', [a, e], f, mat, 'upperarm.' + s, 10, 14); ball('elbow', e, 2.7, mat, 'forearm.' + s, 10); d = (w - e).normalized().cross(V(1, 0, 0)).normalized()
	for k in (1, -1): tube('radius', [e + d * k * .8, lerp(e, w, .5) + d * k * 1.9, w + d * k * .9], lambda t: 1.05 + .7 * (2 * t - 1) ** 4, mat, 'forearm.' + s, 8, 12)
	ball('wrist', w, (1.9, 2.4, 1.7), mat, 'hand.' + s, 10)
def paw(s, mat, claws='Void', r=1.15):	# a bare foot with toes
	S = side(s); y = S * H.hipw; B = 'foot.' + s; k = H.ankle / 9; T = lambda x, yy, z: V(x * r, y + yy * r + S * x * .16, z * k); tube('sole', [T(-7, 0, 4), T(0, 0, 5.6), T(8, 0, 4), T(13, 0, 2.6)], lambda t: (table([(0, 3.2, 3.6), (.3, 5, 4.8), (.7, 3.6, 6), (1, 2.4, 5.4)], t)), mat, B, 14, 12, up=V(0, 0, 1))
	for i in range(5): yy = (i - 2) * 2.5; L = 19 - abs(i - 2) * 1.2; tube('toe', [T(11, yy, 2.6), T(15, yy * 1.12, 3.2), T(L, yy * 1.18, 1.5)], lambda t: (1.45 - .3 * t) * r, mat, B, 8, 8); tube('claw', [T(L - .6, yy * 1.18, 1.8), T(L + 2.6, yy * 1.2, .5)], lambda t: .8 * (1 - t) + .1, claws, B, 6, 4)
def fur(mat, P, n, long, r=.8, bone='chest', seed=1, lay=.35):	# tufts. P(q) gives a root and the way out of the skin
	q = random.Random(seed)
	for i in range(n): p, o = P(q); L = long * q.uniform(.6, 1.2); d = V(q.uniform(-.25, .25), q.uniform(-.25, .25), -1); b = bone(p) if callable(bone) else bone; tube('tuft', [p - o * .6, p + o * L * lay + d * L * .35, p + o * L * lay * .9 + d * L], lambda t: (r * (1 - t) + .06, r * .6 * (1 - t) + .05), mat, b, 5, 4)
def furbody(mat, n, long, z, u=(0, 360), r=1.0, seed=1):
	def P(q): a = radians(q.uniform(*u)); zz = q.uniform(*z); p = on(a, zz); return p, V(cos(a), sin(a), 0)
	fur(mat, P, n, long, r, bw, seed)
def furlimb(mat, a, b, r0, r1, bone, n, long, r=1.0, seed=1):
	x = (b - a).normalized(); f = V(1, 0, 0); f = (f - x * f.dot(x)).normalized(); g = x.cross(f)
	def P(q): t = q.random(); w = q.uniform(0, 2 * pi); o = f * cos(w) + g * sin(w); return lerp(a, b, t) + o * lerp(r0, r1, t) * .92, o
	fur(mat, P, n, long, r, bone, seed)
def toward(g, target): d = Vector(target) - g; return d.normalized(), d.length
def sword(s, g, target, w=3.6, mat='Steel', guard='Steel', grip='Leather', cross=13, curve=0, edge=None, wfn=None, pommel=2.8, thick=1, fuller=True, tip=.12, handle=11):	# point is where the tip rests
	d, L = toward(g, target); M, B = weapon_at(s, g, d); wrapgrip(M, B, -handle, 8, 1.1, grip); lathe(M, B, [(-handle - 4.4, .5), (-handle - 3.4, pommel * .9), (-handle - 1.6, pommel), (-handle - .4, 1.2)], guard); tube('guard', [M @ V(10 + (abs(z) / cross) ** 2 * 2, 0, z) for z in (-cross, -cross * .5, 0, cross * .5, cross)], lambda t: 1.3 + .7 * abs(2 * t - 1) ** 2 + .7 * exp(-((t - .5) / .1) ** 2), guard, B, 8); blade(M, B, 10, L, w, mat, thick, curve, tip, fuller, edge, wfn); H.carry[B] = -34; return M, B, L
# ---------- Weapons ----------
def weapon_at(s, grip, dirn, back=0):
	"""starts a weapon: its X runs from the hand toward the point"""
	n = 'weapon' if s == 'R' else 'weapon2'; d = Vector(dirn).normalized(); bone_(n, 'hand.' + s, grip, grip + d * 30); f = d.cross(V(1, 0, 0)); return look(grip, d, V(0, 1, 0) if abs(d.z) > .97 else V(0, 0, 1) if abs(d.x) > .75 else f if f.z > 0 else -f), n	# the flat of a blade faces the front
def blade(M, B, x0, x1, w, mat='Steel', thick=1.1, curve=0, tip=.12, fuller=True, edge=None, wfn=None):
	rows = []; n = 26
	for i in range(n + 1): t = i / n; x = lerp(x0, x1, t); ww = w * (wfn(t) if wfn else 1 - .25 * t) * min(1, (1 - t) / tip) ** .7 + .06; c = curve * t * t; rows.append([M @ V(x, y * thick * (min(1, (1 - t) / tip) ** .5), c + z * ww) for y, z in ((0, 1), (.7, .45), (.45 if fuller else 1, 0), (.7, -.45), (0, -1), (-.7, -.45), (-.45 if fuller else -1, 0), (-.7, .45))])
	return finish('blade', grid(rows, True, (True, True)), mat, B, 0, 0, False, (lambda f: edge if f.index % 8 in (0, 3, 4, 7) else mat) if edge else None)
def haft(M, B, x0, x1, r=1.5, mat='Wood', bend=0): return tube('haft', [M @ V(lerp(x0, x1, t), 0, bend * sin(pi * t)) for t in (i / 10 for i in range(11))], lambda t: r * (1 + .05 * sin(t * 37)), mat, B, 10)
def lathe(M, B, rows, mat, n=20, sub=1, thick=0, cap=(True, True)):	# rows: place along the weapon, radius
	return finish('lathe', grid([[M @ V(x, cos(u) * r, sin(u) * r) for u in (2 * pi * i / n for i in range(n))] for x, r in rows], True, cap), mat, B, sub, thick)
def wrapgrip(M, B, x0, x1, r, mat='Leather'): n = int((x1 - x0) / .28); tube('grip', [M @ V(x0 + i * .28, cos(i * .9) * r, sin(i * .9) * r) for i in range(n)], .62, mat, B, 5)

# ---------- One mesh, one skeleton, two movements ----------
def turn(name, axis, deg):
	b = H.rig.pose.bones[name]; M = b.bone.matrix_local.to_3x3(); b.rotation_quaternion = b.rotation_quaternion @ (M.inverted() @ Matrix.Rotation(radians(deg), 3, axis) @ M).to_quaternion()
def lift(cm): b = H.rig.pose.bones['body']; b.location = b.bone.matrix_local.to_3x3().inverted() @ V(0, 0, cm / 100 * H.scale)
def step(s, X, Z, toe, lean, bob):	# puts an ankle X cm ahead of the hip and Z off the floor
	A, B_ = H.hip - H.knee, H.knee - H.ankle; Z += 19 * sin(radians(toe)); drop = H.hip * cos(radians(lean)) + bob - Z; r = min((A + B_) * .999, max(24, math.hypot(X, drop))); th = degrees(math.atan2(X, drop) + math.acos((A * A + r * r - B_ * B_) / (2 * A * r))); kn = degrees(math.acos((A * A + B_ * B_ - r * r) / (2 * A * B_))) - 180; turn('thigh.' + s, 'Y', -(th + lean)); turn('shin.' + s, 'Y', -kn); turn('foot.' + s, 'Y', toe + th + kn)
def sway(i, out, back=0):
	u = SWAY[i]; b = H.rig.pose.bones[f'sway{i}']; M = b.bone.matrix_local.to_3x3(); b.rotation_quaternion = b.rotation_quaternion @ (M.inverted() @ Matrix.Rotation(radians(-out), 3, V(-sin(u), cos(u), 0)) @ Matrix.Rotation(radians(back), 3, 'Y') @ M).to_quaternion()
def run(k):
	ph = 2 * pi * k; lean = H.lean; bob = -4.5 - 3 * cos(ph * 2); down, per = .75, .03; half = down / per; lift(bob); turn('body', 'Y', lean); turn('body', 'Z', 5 * sin(ph)); turn('chest', 'Z', -11 * sin(ph)); turn('chest', 'Y', 3 + 1.5 * cos(ph * 2)); turn('head', 'Y', -lean - 1 - 2 * cos(ph * 2 - .6)); turn('head', 'Z', 5 * sin(ph))
	for s, o in (('L', 0), ('R', pi)):
		u = math.remainder(ph + o, 2 * pi)
		if abs(u) <= down: x, z, toe = -u / per, H.ankle, 26 * max(0, u / down - .6) / .4
		else: q = (u - down if u > 0 else u + 2 * pi - down) / (2 * pi - 2 * down); q2, q3 = q * q, q ** 3; x = half * (6 * q2 - 4 * q3 - 1) - 85 * (q3 - 2 * q2 + q) - 130 * (q3 - q2); z = H.ankle + 32 * sin(pi * q ** .85) ** 1.3; toe = (26 + 30 * sin(pi * min(1, q * 1.4))) * (1 - q2 * (3 - 2 * q))
		step(s, x - 9, z, toe, lean, bob)
	for s, o in (('L', 1), ('R', -1)):
		f = H.free.get(s, 1); turn('upperarm.' + s, 'Y', o * 30 * f * sin(ph) + 5); turn('forearm.' + s, 'Y', -34 * f + o * 9 * f * sin(ph - .5))
	for b, q in H.carry.items(): turn(b, 'Y', q + 3 * sin(ph * 2)) ; turn(b, 'Z', H.fan.get(b, 0))
	for i in range(6): u = SWAY[i]; sway(i, 7 * max(0, -cos(u)) + 9 * max(0, cos(u)) + 5 * sin(ph * 2 - 1 + u), 14)
	H.extra and H.extra('Run', ph)
def idle(k):
	ph = 2 * pi * k; bob = -.8 + .7 * sin(ph); lift(bob)
	for s, x in (('L', 5), ('R', -6)): q = side(s) * H.splay; turn('thigh.' + s, 'X', q); step(s, x, H.ankle, 0, 0, bob - (H.hip - H.ankle) * (1 / cos(radians(q)) - 1)); turn('foot.' + s, 'X', -q)
	turn('body', 'Y', H.hunch * .4); turn('chest', 'Y', H.hunch + 1.2 * sin(ph)); turn('head', 'Y', -H.hunch * 1.2 + 1.4 * sin(ph - .7)); turn('head', 'Z', 3 * sin(ph))
	for s, o in (('L', 1), ('R', -1)): turn('upperarm.' + s, 'Y', 1.6 * sin(ph - .4)); turn('upperarm.' + s, 'X', o * 1.0 * sin(ph)); turn('forearm.' + s, 'Y', -1.6 * sin(ph - .8))
	for i in range(6): sway(i, 1.4 * sin(ph * 2 + SWAY[i]))
	H.extra and H.extra('Idle', ph)
H.lean, H.free, H.extra, H.carry, H.fan, H.splay, H.hunch = 13, {}, None, {}, {}, 5, 0
def build(name, out, bake=True, size=2048, tris=85000):
	bpy.ops.object.select_all(action='DESELECT')
	for o in PARTS: o.select_set(True)
	bpy.context.view_layer.objects.active = PARTS[0]; bpy.ops.object.join(); B = bpy.context.view_layer.objects.active; B.name = B.data.name = name; n = sum(len(p.vertices) - 2 for p in B.data.polygons)
	if n > tris: m = B.modifiers.new('Less', 'DECIMATE'); m.ratio = tris / n; bpy.ops.object.modifier_apply(modifier='Less')
	if H.scale != 1: B.data.transform(Matrix.Scale(H.scale, 4))
	arm = bpy.data.armatures.new(name + 'Skeleton'); R = H.rig = bpy.data.objects.new('Rig', arm); SC.collection.objects.link(R); bpy.context.view_layer.objects.active = R; bpy.ops.object.mode_set(mode='EDIT')
	for q, (p, a, b) in BONES.items():
		e = arm.edit_bones.new(q); e.head, e.tail = a / 100 * H.scale, b / 100 * H.scale
		if p: e.parent = arm.edit_bones[p]
		f = (b - a).normalized(); e.align_roll(V(1, 0, 0) if abs(f.x) < .8 else V(0, 0, 1))
	bpy.ops.object.mode_set(mode='OBJECT'); B.parent = R; B.modifiers.new('Rig', 'ARMATURE').object = R; miss = {g.name for g in B.vertex_groups} - set(BONES); loose = sum(1 for v in B.data.vertices if abs(sum(g.weight for g in v.groups) - 1) > .02); low = min(v.co.z for v in B.data.vertices) * 100
	print(f'{name}: {n} triangles made, {sum(len(p.vertices) - 2 for p in B.data.polygons)} kept, {len(BONES)} bones, {len(PARTS)} pieces, unknown bones {miss or "none"}, loose vertices {loose}, lowest point {low:.1f} cm', flush=True); assert not miss and not loose
	SC.render.fps = 30; R.animation_data_create()
	for act_, f, N in (('Idle', idle, 90), ('Run', run, 12)):
		act = bpy.data.actions.new(act_); act.use_fake_user = True; R.animation_data.action = act
		for i in range(N + 1):
			if i % (3 if N > 20 else 1): continue
			for b in R.pose.bones: b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = (1, 0, 0, 0); b.location = (0, 0, 0)
			f((i % N) / N)
			for b in R.pose.bones: b.keyframe_insert('rotation_quaternion', frame=i)
			R.pose.bones['body'].keyframe_insert('location', frame=i)
		act.use_frame_range = True; act.frame_start, act.frame_end = 0, N; act.use_cyclic = True; tr = R.animation_data.nla_tracks.new(); tr.name = act_; tr.strips.new(act_, 0, act); tr.mute = True; R.animation_data.action = None
	import numpy as np
	for tr in R.animation_data.nla_tracks:
		tr.mute = False; lows = []
		for fr in ((0, 45) if tr.name == 'Idle' else (0, 2, 4, 6, 8, 10)):
			SC.frame_set(fr); e = B.evaluated_get(bpy.context.evaluated_depsgraph_get()); a = np.empty(len(e.data.vertices) * 3, np.float32); e.data.vertices.foreach_get('co', a); z = a[2::3]; i = int(z.argmin()); lows.append((round(float(z[i]) * 100, 1), max(((g.weight, B.vertex_groups[g.group].name) for g in B.data.vertices[i].groups))[1]))
		tr.mute = True; print('  ', tr.name, 'lowest', min(lows), flush=True)
	SC.frame_set(0)
	for b in R.pose.bones: b.rotation_quaternion = (1, 0, 0, 0); b.location = (0, 0, 0)
	bpy.ops.object.select_all(action='DESELECT'); B.select_set(True); bpy.context.view_layer.objects.active = B
	if bake: textures(name, B, size)
	bpy.ops.wm.save_as_mainfile(filepath=f'{out}/{name}.blend', compress=True)
	if bake:
		for t in R.animation_data.nla_tracks: t.mute = False
		R.select_set(True); bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb', use_selection=True, export_animation_mode='NLA_TRACKS', export_image_format='JPEG', export_jpeg_quality=85)
def textures(name, B, size):
	bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=radians(62), island_margin=.001); bpy.ops.object.mode_set(mode='OBJECT'); SC.render.engine = 'CYCLES'; SC.cycles.device = 'CPU'; SC.render.bake.margin = 4; used = [m.name for m in B.data.materials]; D = {k: d for k, d in MATS.items() if d['m'].name in used}; img = {}; shine = any(d['glow'] for d in D.values())
	for kind, samples in [('Color', 4), ('ORM', 1), ('Normal', 1)] + ([('Glow', 1)] if shine else []):
		im = bpy.data.images.new(f'{name}_{kind}', size, size); im.colorspace_settings.name = 'sRGB' if kind in ('Color', 'Glow') else 'Non-Color'; img[kind] = im; SC.cycles.samples = samples
		for d in D.values():
			T = d['m'].node_tree; N = T.nodes; o = next(n for n in N if n.type == 'OUTPUT_MATERIAL'); t = N.new('ShaderNodeTexImage'); t.image = im; N.active = t; e = N.get('BakeE') or N.new('ShaderNodeEmission'); e.name = 'BakeE'; T.links.new(e.outputs[0], o.inputs[0])
			for l in list(e.inputs[0].links): T.links.remove(l)
			if kind == 'Color': T.links.new(d['col'], e.inputs[0])
			elif kind == 'ORM': c = N.new('ShaderNodeCombineColor'); c.inputs[0].default_value = 1; c.inputs[2].default_value = d['metal']; T.links.new(d['ro'], c.inputs[1]); T.links.new(c.outputs[0], e.inputs[0])
			elif kind == 'Glow':
				if d['em']: T.links.new(d['em'], e.inputs[0])
				else: e.inputs[0].default_value = (*(d['glow'][0] if d['glow'] else (0, 0, 0)), 1)
			else: T.links.new(next(n for n in N if n.type == 'BSDF_PRINCIPLED').outputs[0], o.inputs[0])
		bpy.ops.object.bake(type='NORMAL' if kind == 'Normal' else 'EMIT'); im.pack()
	m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; b = next(n for n in T.nodes if n.type == 'BSDF_PRINCIPLED'); tex = {}
	for k in img: tex[k] = T.nodes.new('ShaderNodeTexImage'); tex[k].image = img[k]
	T.links.new(tex['Color'].outputs[0], b.inputs['Base Color']); s = T.nodes.new('ShaderNodeSeparateColor'); T.links.new(tex['ORM'].outputs[0], s.inputs[0]); T.links.new(s.outputs[1], b.inputs['Roughness']); T.links.new(s.outputs[2], b.inputs['Metallic']); n = T.nodes.new('ShaderNodeNormalMap'); T.links.new(tex['Normal'].outputs[0], n.inputs[1]); T.links.new(n.outputs[0], b.inputs['Normal'])
	if shine: T.links.new(tex['Glow'].outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = max(d['glow'][1] for d in D.values() if d['glow'])
	B.data.materials.clear(); B.data.materials.append(m)
	for p in B.data.polygons: p.material_index = 0
