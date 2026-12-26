# The Religious Shrimp in the clothes of its picture: gold plate, two stoles and a staff with a moon on it. Its head, tail and claws come from shrimp.py
import os
import kit
from kit import *
SRC = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'shrimp.py')).read()
def part(start, end): a = SRC.index(start); return SRC[a:SRC.index(end, a)]
def borrowed(code, up, more=None):	# runs a piece of shrimp.py and lifts what it makes
	ns = dict(vars(kit)); ns.update(more or {}); n = len(PARTS); ns['bone'] = lambda q, p, a, b: bone_(q, p, Vector(a) + V(0, 0, up), Vector(b) + V(0, 0, up)); exec(compile(code, 'shrimp.py', 'exec'), ns)
	for o in PARTS[n:]: o.data.transform(Matrix.Translation(V(0, 0, up / 100)))
	return ns
def Shrimp():
	ns = dict(vars(kit)); exec(part("material('Prawn'", "material('Cloth'") + part("material('Pearl'", "# ---------- Shapes"), ns); material('Moon', hexc('7FA6AA'), hexc('3D5F68'), .3, .6, scale=9, bump=.25, dust=.05, speck=hexc('A8C4BE')); material('Cream', hexc('B9AD96'), hexc('756A56'), .92, scale=8, bump=.5, dust=.12, pattern='weave'); material('Plate', hexc('8F7746'), hexc('4B3A20'), .4, 1, scale=9, bump=.4, dust=.1)
	body(bulk=1.08, shw=22, hipw=12, elbow={'R': (0, 35, 121), 'L': (-2, 35, 118)}, wrist={'R': (23, 34, 123), 'L': (11, 37, 97)}); suit('Prawn')
	borrowed(part('# ---------- Head', '# Halo: beaten'), 20); at = V(-15, 0, 186); halo(at, 27, 'Gold', 24, 9); tube('mount', [V(-10, 0, 160), at - V(0, 0, 27)], 1.2, 'Gold', 'head', 8); [tube('neckring', [V(0, 0, 150 + i * 5), V(0, 0, 153 + i * 5), V(0, 0, 156 + i * 5)], lambda t, i=i: (12 - i * .5, 12.6 - i * .5), 'PrawnDark' if i % 2 else 'Prawn', 'chest' if i < 2 else 'head', 24, 6, up=V(1, 0, 0)) for i in range(4)]
	TP, TD, TL = [V(-12, 0, 90)], [], []; a = 108
	for i in range(7): TD.append(V(-sin(radians(a)), 0, cos(radians(a)))); TL.append(16.5 - i * .9 if i < 6 else 24); TP.append(TP[-1] + TD[-1] * TL[-1]); a += 9 + i * 4.6 if i < 5 else -16; bone_(f'tail{i+1}', f'tail{i}' if i else 'body', TP[-2] + V(0, 0, 14), TP[-1] + V(0, 0, 14))
	borrowed(part('# ---------- Tail', '# ---------- Arms'), 14, dict(TP=TP, TD=TD, TL=TL))
	wear('tunic', 0, 360, H.hip, H.sho + 1, 'Cream', .8, None, 0, 60, 20, bw, fold=.4); breast('Plate', 'Gold', 2.4, belly=1.5); gorget('Plate', 'Gold', 3); wear('collar', 0, 360, lambda u: H.sho - 4 - 7 * max(0, cos(radians(u))), H.neck - 1, 'Plate', 3.6, 'Gold', 1, 48, 8, 'chest'); chevrons('Gold', 4.6, (124, 117), 40, 9, r=.6); scrolls('Gold', 4.6, [(S * u, z, S * w) for S in (1, -1) for u, z, w in ((44, 132, 1), (50, 120, -1))], r=.35)
	p = on(0, 136, 5.8); ring('medal', p, (6.4, 5), .8, 'Gold', 'chest', V(1, 0, .1), 28, 8); ball('disc', p - V(.6, 0, 0), (.9, 4.6, 6), 'Plate', 'chest', 18); tube('cross', [p + V(.7, 0, -4.6), p + V(.7, 0, 4.6)], .8, 'Gold', 'chest', 6); tube('cross', [p + V(.7, -3.2, 1), p + V(.7, 3.2, 1)], .8, 'Gold', 'chest', 6)
	skirt('Cream', 52, (24, 146), 2.4, 9, 1.5, 3, 'Gold', folds=13); skirt('Cream', 52, (214, 336), 2.4, 9, 1.5, 3, 'Gold', folds=13, seed=4); skirt('Rag', 56, (-24, 24), 2, 5, 1, 10, folds=17); tabard('Red', 11, 58, 4, 9)
	for S in (1, -1):
		wear('stole', S * 17, S * 38, 50, H.sho + 2, 'Red', lambda u, z: 5.4 + 1.5 * smooth((H.hip - z) / 40), 'Gold', .9, 8, 44, hw(H.hip, 44), flare=7); [tube('mark', [on(radians(S * 27.5 + q), z + c, 7.4 + 7 * smooth((H.hip + 4 - z) / 70)) for q, c in w], .5, 'Gold', hw(H.hip, 44), 6, 14) for z in (138, 74, 62) for w in (((0, -5), (0, 5)), ((-5, 1), (5, 1)), ((-5, -3), (0, -5), (5, -3)), ((-3, 4), (0, 6), (3, 4)))]
		locks(lambda k, q, S=S: tuple(on(radians(S * lerp(18, 37, k)), z, 11.5) for z in (51, 48, 45, 42)), 12, 'Gold', .6, hw(H.hip, 44), spread=.2)
	for h in (0, pi): tube('rope', [on(radians(u), H.hip + 7, 7) + V(0, 0, sin(radians(u * 17) + h) * 1.3) + V(cos(radians(u)), sin(radians(u)), 0) * cos(radians(u * 17) + h) * 1.3 for u in range(0, 361, 3)], 1.35, 'Rope', 'body', 7)
	belt(H.hip + 12, 1.8, 'Leather', 5); pouch(-62, H.hip - 1, (5, 11, 14), 'Leather', 8); chain([on(radians(6), H.hip + 6, 8), on(radians(6), H.hip - 8, 9), on(radians(7), H.hip - 24, 10)], 'Gold', hw(), 1.7, .42); smallskull(on(radians(7), H.hip - 27, 10), (1, 0, 0), 5, 'Gold', hw())
	pin = {}; exec(part('def pincer(', 'for s, S in ((\'L\', 1)'), dict(vars(kit)), pin); pincer = pin['pincer']
	for s, S in BOTH:
		arm(s, 'Cream', 1.05); e, w = H.E[s], H.W[s]; pauldron(s, 'Plate', 'Gold', 1.2, 3); tube('sleeve', [H.S[s], lerp(H.S[s], e, .6), e, lerp(e, w, .45)], lambda t: (8 + 5 * t, 8 + 7 * t), 'Cream', lambda c, s=s, e=e, w=w: (lambda k: {'upperarm.' + s: 1 - k, 'forearm.' + s: k})(smooth((c - e).dot((w - e).normalized()) / 12 + .3)), 26, 22, cap=(False, False), thick=.9, two=lambda f: 'Gold' if f.index >= 26 * 20 else 'Cream', shape=lambda u, t: 1 + .07 * sin(u * 5 + t * 4) * t)
		tube('claw arm', [lerp(e, w, .2), lerp(e, w, 1.02)], lambda t: 5 - .8 * t, 'PrawnDark', 'forearm.' + s, 14, 8); M = look(w, (w - e) if s == 'L' else V(1, 0, .06), V(-1, 0, .3) if s == 'L' else V(0, 1, 0)); pincer(M, 'hand.' + s, .98, 20)
		if s == 'L': vambrace(s, 'Plate', 'Gold', False, 1.12)
		leg(s, 'Prawn', .92); y = S * H.hipw; [tube('band', [V(0, y, z + 5), V(0, y, z), V(0, y, z - 4)], lambda t, r=r: r + .8 * t, 'PrawnDark' if i % 2 else 'Prawn', ('thigh.' if z > 50 else 'shin.') + s, 18, 6, up=V(1, 0, 0)) for i, (z, r) in enumerate(((66, 7.6), (58, 7.4), (40, 6.6), (32, 6.4), (24, 5.6), (16, 5)))]; ball('knee', V(1.5, y, H.knee), (7, 7, 7), 'PrawnDark', 'shin.' + s, 16); tube('kneespine', [V(7, y, H.knee), V(13, y, H.knee + 4)], lambda t: 1.6 * (1 - t) + .1, 'Prawn', 'shin.' + s, 7)
		for q in (-24, 0, 24, 180): d = V(cos(radians(q)), sin(radians(q)), 0); L = 20 if q < 90 else 10; tube('toe', [V(0, y, 9), V(0, y, 7) + d * 5, V(0, y, 4.4) + d * L * .6, V(0, y, 1.2) + d * L], lambda t: (3.6 * (1 - t) ** .7 + .2, 3.6 * (1 - t) ** .6 + .2), 'Prawn', 'foot.' + s, 10, 14)
	g = V(H.W['R'].x + 15, H.W['R'].y - 1, 123); M, B = weapon_at('R', g, (0, 0, 1)); low = 3 - g.z; haft(M, B, low, 66, 1.8, 'Moon'); lathe(M, B, [(low - 2.6, .3), (low + 1, 2.6), (low + 4, 3.2), (low + 8, 2.2)], 'Plate'); wrapgrip(M, B, -52, -24, 1.7, 'Rope'); [ring('collar', M @ V(x, 0, 0), 2.5, .9, 'Gold', B, V(0, 0, 1), 20, 6) for x in (-54, -22, 14, 34, 54)]; lathe(M, B, [(50, 2), (54, 3.4), (62, 2.6), (67, 4.6), (70, 3)], 'Plate')
	C = M @ V(94, 0, 0)	# the moon, open to the sky and leaning
	tube('moon', [C + V(0, cos(q) * 21, sin(q) * 21) for q in (radians(lerp(-222, 62, i / 40)) for i in range(41))], lambda t: (1.5 * sin(pi * t) + .12, 5.6 * sin(pi * t) ** .8 + .12), 'Moon', B, 8, 70, up=V(1, 0, 0)); [tube('barb', [M @ V(70, 0, 0), M @ V(72, S * 6, 0), M @ V(68, S * 11, 0)], lambda t: 1.8 * (1 - t) + .1, 'Moon', B, 7) for S in (1, -1)]; H.free.update(R=0, L=.6); H.carry[B] = 28; H.lean = 13
	def f(act, ph):
		r = act == 'Run'
		for i in range(7): turn(f'tail{i+1}', 'Y', ((5 if i else 9) + 3.6 * sin(ph * 2 - i * .75)) if r else 1.6 * sin(ph - i * .6)); turn(f'tail{i+1}', 'Z', 3.6 * sin(ph - i * .55))
		for s, o in (('L', 0), ('R', .8)):
			for i in range(3): turn(f'feeler{i+1}.{s}', 'Y', -7 - 4 * sin(ph * 2 - i * .8) if r else 3 * sin(ph - i * .7 + o))
	H.extra = f
BOTH = (('L', 1), ('R', -1))
