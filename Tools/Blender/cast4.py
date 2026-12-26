# What makes each fighter easy to know in the dark: one sign each, added to the body in cast.py, cast2.py or cast3.py.
# And the twenty-first: the Squirrel, with the Nutcracker.
from kit import *
import kit
BOTH = (('L', 1), ('R', -1))
def held(n='weapon', up=None):	# a weapon's own space again: its X runs from the hand to the point
	_, a, b = BONES[n]; d = (b - a).normalized(); f = d.cross(V(1, 0, 0)); return look(a, d, up or (V(0, 1, 0) if abs(d.z) > .97 else V(0, 0, 1) if abs(d.x) > .75 else f if f.z > 0 else -f)), n
def crack(points, out, r, core, bone='chest', dark='Void'):	# a break in a plate, with light at the bottom of it
	P = [on(radians(u), z, out) for u, z in points]; Q = [on(radians(u), z, out + .45) for u, z in points]; n = 34
	tube('break', P, lambda t: (.5, r * (1.5 * sin(pi * min(1, t + .08)) + .3) * (1 + .3 * sin(t * 41))), dark, bone, 8, n); tube('core', Q, lambda t: (.45, r * (.62 * sin(pi * min(1, t + .08)) + .08) * (1 + .4 * sin(t * 37))), core, bone, 6, n)

def Unbroken():	# the blow that was meant to end him is still open across his chest
	lit('Still', 'A9CCFF', 1.5); q = random.Random(3)
	def jag(a, b, n, w): return [(lerp(a[0], b[0], i / n) + (q.uniform(-w, w) if 0 < i < n else 0), lerp(a[1], b[1], i / n) + (q.uniform(-w, w) * .7 if 0 < i < n else 0)) for i in range(n + 1)]
	M_ = jag((48, 146), (-36, 100), 11, 3); crack(M_, 5.9, .85, 'Still')
	for i, d, n in ((2, (6, -13), 3), (3, (-13, 11), 3), (4, (10, -12), 3), (5, (-16, 9), 4), (6, (-3, -14), 3), (7, (-15, 7), 3), (8, (9, -11), 3), (9, (-12, 3), 3)): c = M_[i]; crack(jag(c, (c[0] + d[0], c[1] + d[1]), n, 1.8), 5.75, .33, 'Still')
	for i in (4, 6): u, z = M_[i]; c = on(radians(u + 5), z + 4, 6.6); box('chip', look(c, V(1, .3, .4)), (.7, 3.4, 2.6), 'Steel', 'chest', .2)	# a piece that never came all the way off
def Curseborn():	# the ring that chose him
	lit('RubyGlow', 'FF1238', 3.2); g = BONES['weapon'][1]; r = g + V(3.4, 2.4, 5.4); ring('signet', r, 2.7, .8, 'Gold', 'hand.R', V(0, 1, .2), 22, 8); ball('stone', r + V(2.7, .6, 1.4), (2.1, 1.9, 2.4), 'RubyGlow', 'hand.R', 10)
	e, w = H.E['R'], H.W['R']; d = (w - e).normalized(); s = d.cross(V(1, 0, 0)).normalized(); f = s.cross(d)
	for k in range(4): tube('vein', [lerp(w, e, t) + (s * cos(k * 1.6 + t * 3) + f * sin(k * 1.6 + t * 3)) * lerp(4.9, 7.3, t) for t in (0, .2, .4, .6 - .07 * k)], lambda t: .5 * (1 - t) + .06, 'RubyGlow', 'forearm.R', 5, 16)	# it runs up his arm from there
def Squalaef():	# the coast that is not there any more: its crest on his shield, a fin on his back
	material('Crest', hexc('C9D6CE'), hexc('7E9690'), .4, .8, scale=9, bump=.3, dust=.05); material('Fin', hexc('2F6A70'), hexc('123238'), .34, .7, scale=8, bump=.35, dust=.05, speck=hexc('8FB3A4'), speckat=(.6, .7))
	c = H.W['L'] + V(4, 9, 2); M = look(c, V(.25, 1, .05).normalized()); at = lambda y, z, o=.9: M @ V(5.5 * (1 - (y * y + z * z) / 729) - 2 + o, y, z)
	rows = [[at(-9 + 13 * t + 9 * t * t - w * (8.6 * (1 - t) ** .8), -4 + 21 * t ** .85, 1.7) for w in (-1, -.4, .3, 1)] for t in (i / 12 for i in range(13))]; finish('fin', grid(rows, False), 'Crest', 'hand.L', 0, 1.1)
	for i, z in enumerate((-8, -13, -18)): tube('wave', [at(y, z + 1.9 * sin(y * .55 + i * 1.4), 1.2) for y in (lerp(-1, 1, k / 24) * (19 - i * 3.4) for k in range(25))], .95, 'Crest', 'hand.L', 6, 50)
	ring_(M @ V(1.2, 0, 0), M.to_3x3() @ V(0, 24.6, 0), M.to_3x3() @ V(0, 0, 24.6), 1.1, 'Fin', 'hand.L', 44, 6)
	rows = [[V(-12 - 21 * sin(pi * min(1, t * 1.06)) ** 1.2 * q - 9 * t * q, 0, lerp(104, 150, t) + 13 * q * (1 - t) - 4 * q) for q in (0, .35, .7, 1)] for t in (i / 14 for i in range(15))]; finish('dorsal', grid(rows, False), 'Fin', 'chest', 0, 1.8)
	for i in range(6): t = .12 + i * .14; tube('ray', [V(-13, 0, lerp(104, 150, t)), V(-12 - 20 * sin(pi * min(1, t * 1.06)) ** 1.2 - 8 * t, 0, lerp(104, 150, t) + 12 * (1 - t) - 4)], lambda q: 1.3 * (1 - q) + .5, 'Crest', 'chest', 6)
	for s, S in BOTH:
		e, w = H.E[s], H.W[s]; d = (w - e).normalized(); o = V(-.75, S * .7, 0); o = (o - d * o.dot(d)).normalized(); rows = [[lerp(e, w, t) + o * (4.6 + q * 13 * sin(pi * t) ** .8) - d * 7 * q for q in (0, .5, 1)] for t in (i / 10 for i in range(1, 10))]; finish('armfin', grid(rows, False), 'Fin', 'forearm.' + s, 0, 1)
		y = S * H.hipw; rows = [[V(-6.4 - q * 10 * sin(pi * t) ** .8, y, lerp(H.knee - 4, 14, t) + 6 * q) for q in (0, .5, 1)] for t in (i / 10 for i in range(1, 10))]; finish('legfin', grid(rows, False), 'Fin', 'shin.' + s, 0, 1)
		for i in range(3): tube('gill', [on(radians(S * (56 + i * 6)), 136 - i, 4.4), on(radians(S * (60 + i * 6)), 128, 4.8), on(radians(S * (56 + i * 6)), 119 + i, 4.2)], .8, 'Void', 'chest', 6, 12)
def Ranger():	# nothing he carries has been invented yet
	lit('Sunline', 'FF7A18', 2.6); material('Chrome', hexc('C9CBD2'), hexc('6D7078'), .14, 1, scale=7, bump=.06, dust=.03); T = H.face
	rows = [[T(cos(u) * 12.4 + .2, sin(u) * 11.2, z) for u in (radians(-96 + 192 * i / 26) for i in range(27))] for z in (7.4, 8.6, 10.6, 11.8)]; finish('visor', grid(rows, False), 'Sunline', 'head', 0, .7)
	for z in (6.9, 12.3): tube('rail', [T(cos(u) * 12.7 + .2, sin(u) * 11.5, z) for u in (radians(-100 + 200 * i / 26) for i in range(27))], .6, 'Chrome', 'head', 6, 40)
	p = on(0, 126, 5.8); lathe(look(p, (1, 0, 0)), 'chest', [(-1, 6.6), (.8, 6.8), (1.8, 5.8), (1.4, 4.8)], 'Chrome', 28, 0); ball('sun', p + V(.8, 0, 0), (1.3, 3.6, 3.6), 'Sunline', 'chest', 16); [tube('wire', [p + V(-.5, S * 5, 3), on(radians(S * 40), 134, 5.4), H.S[s] + V(4, 0, 5)], .75, 'Sunline', 'chest', 6, 18) for s, S in BOTH]
	q = H.S['L'] + V(-3, 5, 11); tube('mast', [q, q + V(-2, 1, 14), q + V(-3, 2, 30)], lambda t: .9 - .5 * t, 'Chrome', 'chest', 7); ball('beacon', q + V(-3, 2, 31), 1.3, 'Sunline', 'chest', 10); ring('dish', q + V(-1.4, 1, 10), 5, .7, 'Chrome', 'chest', V(.8, .3, .5), 22, 6)
	for s, S in BOTH: e, w = H.E[s], H.W[s]; [ring('cuff', lerp(e, w, t), 6.2 - t, (.7, 1.1), 'Sunline' if i % 2 else 'Chrome', 'forearm.' + s, w - e, 24, 6) for i, t in enumerate((.4, .5, .6, .7))]
	M, B = held(); tube('edge', [M @ V(12, 0, -1.9), M @ V(60, 0, -1.6), M @ V(86, 0, -.8)], .5, 'Sunline', B, 6)
def Keeper():	# the bell itself, or as much of it as he could carry away. It rides on his back
	c = V(-33, 0, 171); M = look(c, V(-.16, 0, -1), (1, 0, 0)); lathe(M, 'chest', [(-7, 1.6), (-4, 5), (0, 11), (5, 15.6), (16, 18.4), (34, 20.4), (46, 24.6), (55, 31), (58, 32.4), (59, 31), (56, 26), (40, 18), (20, 15.4), (4, 11)], 'Bronze', 44, 1); [ring('band', M @ V(x, 0, 0), r, (1, 1.2), 'Gold', 'chest', V(-.16, 0, -1), 48, 6) for x, r in ((8, 17), (12, 18), (40, 22.4), (52, 29), (57.4, 32.6))]
	ring_(M @ V(-9, 0, 0), M.to_3x3() @ V(5, 0, 0), M.to_3x3() @ V(0, 5, 0), 1.4, 'Gold', 'chest', 20, 8); tube('clapper', [M @ V(20, 0, 0), M @ V(60, 0, 0)], 1.6, 'SteelDark', 'chest', 8); ball('tongue', M @ V(63, 0, 0), 5, 'SteelDark', 'chest', 16)
	for S in (1, -1): chain([M @ V(-2, S * 6, 6), H.S['L' if S > 0 else 'R'] + V(-4, -S * 7, 15), on(radians(S * 34), 143, 6), on(radians(S * 22), 124, 6.6)], 'Rust', 'chest', 2.2, .6)
	for i in range(14): u = 2 * pi * i / 14; tube('letter', [M @ V(24, cos(u) * 19.6, sin(u) * 19.6), M @ V(32, cos(u + .1) * 20.6, sin(u + .1) * 20.6)], .6, 'Gold', 'chest', 5)
def Oracle():	# his fork has been to more services than he has
	lit('Vigil', 'FFB040', 2.6); material('Tongue', hexc('8E3A3A'), hexc('4E1518'), .4, bump=.2, dust=0); M, B = held(); hi = 46
	R3 = M.to_3x3(); side_ = lambda u, r: R3 @ V(0, cos(u) * r, sin(u) * r)
	ring_(M @ V(hi, 0, 0), side_(0, 12), side_(pi / 2, 12), 1.1, 'Bronze', B, 30, 7); [tube('spoke', [M @ V(hi, 0, 0), M @ V(hi, 0, 0) + side_(2 * pi * i / 6, 12)], .7, 'Bronze', B, 6) for i in range(6)]
	for i in range(6):
		p = M @ V(hi, 0, 0) + side_(2 * pi * i / 6, 12)
		if i % 2: candle(p + V(0, 0, 1), 5.5, 'Vigil', B, 1.5)
		else: lathe(look(p - V(0, 0, 2), (0, 0, -1), (1, 0, 0)), B, [(0, .6), (1, 2), (4, 2.6), (6, 4)], 'Gold', 14, 0); ball('tongue', p - V(0, 0, 9), 1.1, 'SteelDark', B, 8)
	for i in range(5): x = -26 + i * 12; q = M @ V(x, 0, 0) + side_(i * 2.2, 2.6); tube('tongue', [q, q + V(1, 0, -5), q + V(2.4, 0, -11), q + V(1.6, 0, -15)], lambda t: (.7 * (1 - t) + .2, 1.9 * (1 - t) ** .6 + .2), 'Tongue', B, 7, 12); ring('nail', M @ V(x, 0, 0), 3, .7, 'Bronze', B, R3 @ V(1, 0, 0), 14, 6)
	smallskull(M @ V(hi - 9, 0, 0) + V(4, 0, 0), (1, 0, .1), 10, 'Bone', B, 'Vigil')
def Lamplighter():	# nobody else carries this color of light
	lit('Hearth', 'FFC060', 5); M, B = held('weapon2' if 'weapon2' in BONES else 'weapon'); p = M @ V(72, 0, 0) + V(0, 22, 15); lantern(p + V(0, 0, 2), 27, 'Bronze', 'Hearth', B)
	for i in range(8): u = radians(118 + i * 18); q = on(u, 38 + 3 * sin(i * 2), 15); chain([on(u, 60, 10), q], 'Bronze', hw(), 1.2, .3); lathe(look(q, (0, 0, -1), (1, 0, 0)), hw(), [(0, .5), (1, 1.6), (4, 1.9), (5, .8)], 'Hearth' if i == 3 else 'Void', 6, 0); ring('cage', q - V(0, 0, 5), 1.9, .4, 'Bronze', hw(), V(0, 0, 1), 10, 5)	# one small lamp for each soul she led. One is still lit
def King():	# the crown broke the day he should have died
	lit('GraveCrown', '18FF60', 2.4); T = H.face; a = T(-.8, 0, 18)
	for u, h, w, lean_ in ((0, 9, 3, 0), (34, 21, 3.4, .1), (72, 15, 3, .2), (112, 22, 3.4, .15), (150, 13, 3, .2), (188, 20, 3.2, .1), (226, 12, 3, .5), (300, 6, 3, .3), (330, 17, 3.2, -.1)):
		q = radians(u); o = V(cos(q), sin(q) * .96, 0); s = V(-sin(q), cos(q), 0); p = a + o * 10.2; rows = [[p + s * (k * w * f) + V(0, 0, h * t) + o * (1.2 + h * .16 * t * t) + s * lean_ * h * t for k in (-1, 0, 1)] for t, f in ((0, 1), (.35, .62), (.7, .7), (1, .22 if h > 11 else .8))]; finish('spike', grid(rows, False), 'Gold', 'head', 0, 1.3)
		if h > 11: ball('gem', p + V(0, 0, h * .4) + o * 2, (1, 1.2, 1.9), 'Emerald', 'head', 10)
	for i, (u, z) in enumerate(((246, 27), (262, 33), (276, 25), (288, 31), (270, 40))): q = radians(u); c = T(-.8, 0, z) + V(cos(q), sin(q), 0) * (13 + i); box('shard', look(c, V(cos(q + i), sin(q), .4), V(.3, .1 * i, 1)), (1.4, 2.6, 5 - .5 * i), 'Gold', 'head', .4); ball('spark', c, .8, 'GraveCrown', 'head', 8)	# the pieces never fell
	tube('wound', [T(9.6, -4.4, 19), T(7.6, -6.2, 15), T(6, -7.4, 9)], lambda t: .7 * (1 - t) + .15, 'GraveCrown', 'head', 6, 12)
def Manishe():	# the mane, and the chain he is buying his way out of
	material('ManeGold', hexc('8A4E22'), hexc('43230F'), .8, bump=.3, dust=.02); material('Links', hexc('A7936A'), hexc('54452A'), .34, 1, scale=8, bump=.3, dust=.05); T = H.face
	def P(k, q): a = q.uniform(0, 2 * pi); c_, s_ = cos(a), sin(a); lay = q.random(); L = q.uniform(18, 27); o = V(-.25 - .5 * lay, s_, c_ * .85 - .1); p = T(lerp(3, -8, lay), s_ * 9.4, 11 + c_ * 11); return p, p + o * L * .5, p + o * L * .92 + V(0, 0, -L * .25), p + o * L + V(-1, 0, -L * .8)
	locks(P, 330, 'ManeGold', 2.3, seed=12)
	locks(lambda k, q: (lambda u: (on(radians(u), 149, 2), on(radians(u), 143, 7.5), on(radians(u + q.uniform(-4, 4)), 134, 8.5), on(radians(u + q.uniform(-7, 7)), q.uniform(119, 130), 6)))(q.uniform(-56, 56)), 170, 'ManeGold', 1.25, 'chest', seed=9)
	for k, z in enumerate((128, 119)): chain([on(radians(u), z - 8 * cos(radians(u)) + 3 * sin(radians(u * 2 + k * 90)), 9 if abs(math.remainder(u, 360)) < 100 else 14) for u in range(-100, 101, 10)], 'Links', 'chest', 3.6, 1.05)
	for s, S in BOTH: e, w = H.E[s], H.W[s]; ring('shackle', lerp(e, w, .9), 7.2, (1.6, 3), 'Links', 'forearm.' + s, w - e, 28, 8); p = lerp(e, w, .9) + V(-3, S * 6, -3); chain([p, p + V(-3, S * 2, -10), p + V(-2, S * 1, -21), p + V(1, 0, -31)], 'Links', 'forearm.' + s, 3, .85)
	ring('collar', V(0, 0, 153), (15, 16), (1.8, 2.8), 'Links', 'chest', V(.15, 0, 1), 40, 8)
def Hundredweight():	# the names of everyone he carried
	material('Shroud', hexc('B5AC98'), hexc('6C6555'), .95, scale=8, bump=.5, dust=.15, pattern='weave'); c = V(-36, 0, 122)
	for i, (y, z) in enumerate(((-13, 30), (13, 31), (0, 43))): tube('shrouded', [c + V(-2, y - 26, z), c + V(-2, y - 20, z), c + V(-2, y, z + 1), c + V(-2, y + 18, z), c + V(-2, y + 27, z - 1)], lambda t: (7.4 * sin(pi * min(1, .12 + t * .8)) ** .5, 8 * sin(pi * min(1, .12 + t * .8)) ** .5), 'Shroud', 'chest', 14, 26, shape=lambda u, t: 1 + .05 * sin(u * 4 + t * 30)); [ring('tie', c + V(-2, y + q, z + .6), 8.2, .8, 'Rope', 'chest', V(0, 1, 0), 22, 6) for q in (-15, 0, 14)]

def Cantor():	# you can see where it was put back together
	lit('Seam', 'D8F6FF', 1.5); q = random.Random(8)
	for i in range(11):
		u, z = q.uniform(-150, 150), q.uniform(104, 146); L = [(u, z)]
		for k in range(q.randint(3, 5)): u += q.uniform(-17, 17); z -= q.uniform(3, 9); L.append((u, z))
		tube('seam', [on(radians(a), b, 1.6) for a, b in L], lambda t: .5 * (1 - t * .6), 'Seam', 'chest' if z > 96 else 'body', 5, 20)
# ---------- New ----------
def Squirrel():	# small, quick and early. A ship's hull for a coat, eleven hours on his tail, and the Nutcracker
	material('Fur', hexc('4A372B'), hexc('1C1410'), .85, scale=9, bump=.4, dust=.04, pattern='fur'); material('Belly', hexc('8C7C68'), hexc('4C4136'), .85, scale=9, bump=.4, dust=.03, pattern='fur'); material('Tuft', hexc('5E4433'), hexc('241912'), .8, bump=.3, dust=.02)
	material('Hull', hexc('5C5D60'), hexc('24262A'), .4, .9, scale=8, bump=.15, dust=.12, speck=hexc('6B4030'), speckat=(.62, .67)); material('HullDark', hexc('1E2127'), hexc('0C0E12'), .35, .8, scale=8, bump=.2, dust=.06); material('Glassy', hexc('10222A'), hexc('060C10'), .05, .9, bump=0, dust=0); lit('Star', '58CFEA', 1.7); lit('Hot', 'FF8434', 1.6)
	body(bulk=1.02, shw=19, hipw=11.5, scale=.84, elbow={'R': (0, 30, 119), 'L': (6, 27, 117)}, wrist={'R': (17, 24, 109), 'L': (25, 10, 116)}); suit('HullDark'); furbody('Belly', 60, 6, (138, 150), (-60, 60), 1.4, 3)
	breast('Hull', 'HullDark', 2.2, ridge=.6, belly=1); wear('seam', -20, 20, 112, 138, 'HullDark', 4.4, None, .8, 14, 12, 'chest'); p = on(0, 126, 6); lathe(look(p, (1, 0, 0)), 'chest', [(-1, 5.6), (1, 5.8), (1.8, 4.8), (1.2, 4)], 'Hull', 26, 0); ball('dial', p + V(.7, 0, 0), (1, 3.4, 3.4), 'Star', 'chest', 16); [box('light', look(on(radians(S * 34), 118 + i * 6, 5), V(1, S * .6, 0)), (.8, 3.4, 1.2), 'Hot' if i == 2 else 'Star', 'chest', .2) for S in (1, -1) for i in range(3)]
	gorget('HullDark', None, 2); ring('seal', V(0, 0, H.neck - 1), (13, 14), (2, 2.6), 'Hull', 'chest', V(.12, 0, 1), 40, 8)
	belt(H.hip + 6, 3, 'HullDark', 4, buck='Hull'); tassets('Hull', 'HullDark', 2, (24, 92), 20, 4.6, 6); [pouch(u, H.hip, (6, 9, 11), 'Leather', 7) for u in (-48, 50, -100, 104)]; [ball('nut', on(radians(u), H.hip + 6, 10) , (2.6, 2.6, 3.2), 'Hot', 'body', 12) for u in (-48, 50)]
	strap([(52, H.sho), (18, 134), (-16, 120), (-58, 106)], 2.6, 'Leather', 5.6); [ball('shell', on(radians(lerp(46, -50, t)), lerp(H.sho - 2, 109, t), 7), (1.5, 1.5, 2.3), 'Hull', 'chest', 8) for i, t in enumerate(k / 8 for k in range(1, 8))]
	for s, S in BOTH:
		arm(s, 'HullDark', 1.02); pauldron(s, 'Hull', 'HullDark', 1.02, 2); vambrace(s, 'Hull', 'HullDark', False); hand(s, 'Fur', (1, 0, 0) if s == 'R' else (.8, -.5, 0), r=1.02, claws='Void'); leg(s, 'HullDark', 1.12); greave(s, 'Hull', 'HullDark', False, r=1.08); paw(s, 'Fur', 'Void', 1.3); h, k, a = V(0, S * H.hipw, H.hip), V(0, S * H.hipw, H.knee), V(0, S * H.hipw, H.ankle); furlimb('Fur', lerp(k, a, .8), a, 6.4, 6.4, 'shin.' + s, 30, 5, 1.2, 8); [ring('band', lerp(k, a, t), 8.4 - 2 * t, .5, 'Star', 'shin.' + s, V(0, 0, 1), 22, 6) for t in (.25,)]
	cape('Black', 74, (70, 290), None, 6.5, 6, 26, None, 2.4, 8); scarf('Black', 4, 14)	# a mantle that went through the fire with him
	# two cells on his back, shaped the way he likes them
	for S in (1, -1): c = V(-19, S * 9, 134); lathe(look(c, (0, 0, -1), (1, 0, 0)), 'chest', [(-10, .6), (-8, 5), (-4, 7.6), (0, 8)], 'HullDark', 20, 1); lathe(look(c, (0, 0, -1), (1, 0, 0)), 'chest', [(0, 6.8), (8, 7), (16, 5.4), (22, 2), (24, .4)], 'Hot', 20, 1); ring('cap', c, 7.8, 1, 'Hull', 'chest', V(0, 0, 1), 26, 6); [tube('cage', [c + V(cos(u) * 7.4, sin(u) * 7.4, 0), c + V(cos(u) * 7.4, sin(u) * 7.4, -10), c + V(cos(u) * 2, sin(u) * 2, -23)], .6, 'Hull', 'chest', 6, 10) for u in (pi / 2, pi, 3 * pi / 2, 0)]
	T = head('Fur', 'ape', H.neck + 3, 1.12, eye='Void', stern=1.5, bumps=[(0, 5, 2.6, 2.6, 2.6), (0, 13.6, 6, 1.4, -2.2), (5.6, 5, 2.2, 2.4, 2.2)]); ball('muzzle', T(13.4, 0, 4.8), (4, 3.8, 3), 'Belly', 'head', 18); [ball('cheek', T(8.6, S * 6, 4.6), (4.4, 3.6, 4.2), 'Belly', 'head', 16) for S in (1, -1)]; ball('nose', T(17, 0, 6.8), (1.3, 1.7, 1.2), 'Void', 'head', 12); tube('mouth', [T(13.4, -3, 2.6), T(16, 0, 2.6), T(13.4, 3, 2.6)], .4, 'Void', 'head', 6, 12)
	for S in (1, -1):
		tube('fang', [T(15.4, S * 1.5, 2.6), T(15.8, S * 1.4, -.6)], lambda t: .75 * (1 - t) + .08, 'White', 'head', 6, 4); ball('eye', T(8.7, S * 4.9, 11.4), (2.3, 2.2, 2.9), 'Void', 'head', 16); ball('slit', T(10.7, S * 5.3, 11.5), (.5, 1.5, .55), 'Star', 'head', 12)
		ear = [T(-1, S * 6.4, 20), T(-1.4, S * 8.4, 27), T(-2, S * 9, 33)]; tube('ear', ear, lambda t: (1.6 * (1 - t) + .3, 4 * sin(pi * min(1, .3 + t * .7)) ** .8 + .2), 'Fur', 'head', 10, 14, up=V(1, 0, 0)); tube('earin', [q + V(1.3, 0, 0) for q in ear], lambda t: (.8 * (1 - t) + .1, 2.4 * sin(pi * min(1, .3 + t * .7)) + .1), 'Belly', 'head', 8, 14, up=V(1, 0, 0)); locks(lambda k, q, S=S: (T(-2, S * 8.6, 31), T(-2.6, S * (9 + k), 36), T(-4, S * (9.4 + 2 * k), 41), T(-6, S * (9.6 + 3 * k), 44)), 14, 'Tuft', 1.1, seed=5); [tube('whisker', [T(14, S * 3, 4 + i), T(14, S * 9, 4.8 + i * 1.6), T(12, S * 14, 4.4 + i * 2)], .13, 'HairDark', 'head', 4, 8) for i in range(3)]
	# a burned hood, and one old cut over the eye
	hood('Black', None, 1.8, 3, 4); [tube('scar', [T(11.6, 2.4, 15.6), T(12.4, 3.4, 12.8), T(12.2, 4.6, 9.4)], lambda t: .35 * sin(pi * t) + .08, 'Belly', 'head', 5, 8)]; hair('Fur', 60, 5, 1.4, line=40, sides=12, up=.2)
	# the tail: up his back and over, thick as a coat
	N_ = 7; P = [V(-13, 0, 92), V(-27, 0, 86), V(-41, 0, 96), V(-49, 0, 116), V(-50, 0, 140), V(-46, 0, 163), V(-52, 0, 182), V(-66, 0, 184)]; [bone_(f'tail{i}', f'tail{i - 1}' if i else 'body', P[i], P[i + 1]) for i in range(N_)]; L = spline(P, 70)
	def w(c): i = min(range(71), key=lambda k: (L[k] - c).length); k = max(0, min(N_ - 1.001, i / 70 * N_ - .5)); j = int(k); return {f'tail{j}': 1 - k + j, f'tail{min(N_ - 1, j + 1)}': k - j}
	fat = lambda t: 4 + 12.5 * sin(pi * min(1, t * .86 + .04)) ** .9; tube('tail', P, lambda t: (fat(t), fat(t) * .82), 'Fur', w, 18, 56); F = frames(L); q = random.Random(4)
	for i in range(620): t = q.random() ** .85; p, x, y, z = F[int(t * 70)]; u = q.uniform(0, 2 * pi); o = (x * cos(u) + y * sin(u) * .82).normalized(); r = p + o * fat(t) * .92; n = q.uniform(9, 16); tube('tuft', [r, r + o * n * .45 + z * n * .3, r + o * n * .55 + z * n * .95], lambda k: (1.9 * (1 - k) + .08, 1.3 * (1 - k) + .06), 'Tuft' if q.random() < .55 else 'Fur', w(r), 5, 4)
	[ring('tailband', F[int(t * 70)][0], fat(t) + 1.6, (1.6, 2.2), 'HullDark' if i else 'Hull', w(F[int(t * 70)][0]), F[int(t * 70)][3], 30, 6) for i, t in enumerate((.12,))]
	# eleven of the twelve hours turn round the end of his tail. The one that is missing is the one he buried
	c, _, y, z = F[60]; ring('hours', c, 23, (.9, 1.5), 'Hull', 'tail5', z, 60, 6); ring('minute', c, 25.6, .4, 'Star', 'tail5', z, 60, 5)
	for i in range(11): u = 2 * pi * (i + .5) / 12; o = y * cos(u) + z.cross(y) * sin(u); box('hour', look(c + o * 23, o), (6.4 if i % 3 == 0 else 4.2, 1.7, 2.4), 'Hot' if i % 3 == 0 else 'Star', 'tail5', .3)
	# the Nutcracker: a long staff with a jaw at the top, shut on something that has not happened yet
	g = H.W['R'] + (H.W['R'] - H.E['R']).normalized() * 8; M, B = weapon_at('R', g, (.13, -.1, 1)); material('Walnut', hexc('5A3A22'), hexc('24140B'), .55, scale=9, bump=.5, dust=.05); X = lambda x, y=0, z=0: M @ V(x, y, z)
	tube('staff', [X(-96), X(-60, .8), X(-20, -.6), X(20, .5), X(56)], lambda t: 2 + .3 * sin(t * 23) + .7 * t * t, 'Walnut', B, 12, 40); wrapgrip(M, B, -8, 10, 2.3, 'Leather'); [ring('ferrule', X(x), r, (1.1, h), 'Hull', B, M.to_3x3() @ V(1, 0, 0), 24, 7) for x, r, h in ((-94, 2.4, 4), (-62, 2.6, 1.6), (24, 2.8, 1.6), (50, 3.4, 3), (56, 4, 2))]; [ring('run', X(x), 2.7, .5, 'Star', B, M.to_3x3() @ V(1, 0, 0), 18, 5) for x in (28, 34)]
	for S in (1, -1):	# the jaws, with teeth
		J_ = [X(56, S * 2), X(63, S * 10), X(74, S * 14), X(86, S * 12.6), X(95, S * 5)]; tube('jaw', J_, lambda t: (3.4 * (1 - t * .72), 2.6 * (1 - t * .6)), 'Hull', B, 10, 26, up=M.to_3x3() @ V(0, 0, 1)); tube('inlay', [p + (M.to_3x3() @ V(0, S * 2.4, 0)) for p in J_[1:4]], .7, 'HullDark', B, 6, 14)
		for i, (x, y) in enumerate(((66, 8.6), (73, 11), (80, 10.8), (87, 9))): q_ = X(x, S * y); d = M.to_3x3() @ V(.1, -S, 0); tube('bite', [q_, q_ + d * 4.2], lambda t: 1.5 * (1 - t) + .1, 'White', B, 7, 6)
		ball('rivet', X(58, S * 3.4, 3), 1.8, 'Hot', B, 12); tube('spring', [X(50 + t * 14, S * 3 + sin(t * 50) * 1.2, -4 + cos(t * 50) * 1.2) for t in (k / 40 for k in range(41))], .4, 'HullDark', B, 5, 60)
	lathe(M @ Matrix.Translation(V(0, 0, 0)), B, [(66, .3), (68, 3.4), (73, 6), (78, 6.4), (79, 6.2)], 'Star', 22, 0); lathe(M, B, [(78, 7.2), (80, 7.6), (84, 6), (87, 2.4), (88, 1.1), (92, .9), (92.4, .2)], 'Walnut', 22, 1); [ring('cap', X(x), r, .7, 'Walnut', B, M.to_3x3() @ V(1, 0, 0), 24, 5) for x, r in ((79, 7.6), (81.6, 7), (84, 5.8))]
	lathe(look(X(46, 0, 3.6), M.to_3x3() @ V(0, 0, 1), M.to_3x3() @ V(1, 0, 0)), B, [(-1, 5), (1, 5.2), (1.8, 4.4), (1.4, 3.6)], 'Hull', 22, 0); ball('face', X(46, 0, 4.8), (3.4, 3.4, 1), 'Glassy', B, 14); tube('hand', [X(46, 0, 6), X(49, 1, 6)], .4, 'Hot', B, 5); tube('hand', [X(46, 0, 6), X(46.6, -2.4, 6)], .4, 'Hot', B, 5)
	H.free.update(R=.2, L=.2); H.hunch = 6
	def f(act, ph):
		for i in range(N_): turn(f'tail{i}', 'Z', (7 if act == 'Run' else 4) * sin(ph - i * .7)); turn(f'tail{i}', 'Y', (5 if act == 'Run' else 1.5) * sin(ph * 2 - i * .6))
	H.extra = f
SIGNS = {f.__name__: f for f in (Cantor, Unbroken, Curseborn, Squalaef, Ranger, Keeper, Oracle, Lamplighter, King, Manishe, Hundredweight)}
