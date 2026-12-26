# The twelve weapon arts, animated in Blender. Needs Blender 5 or its Python module (pip install bpy).
#   python arts.py                  makes the rig and all actions, saves Art/Blender/WeaponArts.blend and bakes them
#   python arts.py --from-blend     bakes what is in Art/Blender/WeaponArts.blend, after you changed it by hand
# The bake is EvoActs.inl. The game plays it on every body, in Unreal and in the browser. Times come from DT_BoaArts.csv.
# In the keys below X is forward, Y the fighter's right, Z up, in cm. Yaw turns right, pitch lifts, roll leans right.
import bpy, sys, os, csv, math
from mathutils import Vector, Matrix
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); P = ROOT + '/Plugins/BellOfAshEvolution/'
BLEND = ROOT + '/Art/Blender/WeaponArts.blend'; FPS = 60
ARTS = {r['---']: r for r in csv.DictReader(open(P + 'Data/DT_BoaArts.csv', encoding='utf8'))}
# Whose body plays it: half the hips, weapon shoulder, arm's reach, other shoulder, its upper arm
BODY = {'LastOrder': (12, (5, 31, 120), 37, (2, -29, 120), 29), 'NineGoodbyes': (10, (5, 28, 119), 37, (2, -26, 121), 30), 'RedOrbit': (9, (0, 18, 122), 54, (0, -18, 122), 28),
	'HighNoon': (10, (4, 22, 118), 38, (1, -21, 118), 28), 'StrikeTheHour': (10, (4, 29, 118), 42, (1, -28, 118), 29), 'BehindYou': (8, (3, 28, 119), 40, (0, -27, 119), 29),
	'ReapTheRow': (10, (2, 56, 218), 96, (2, -56, 218), 40), 'Unasked': (8, (4, 23, 118), 40, (0, -22, 118), 29), 'ElevenCuts': (11, (4, 34, 120), 42, (1, -33, 120), 30),
	'FullThrottle': (10, (7, 27, 118), 42, (4, -26, 118), 30), 'SheDances': (8, (0, 20, 119), 56, (0, -20, 119), 29), 'WeighAnchor': (13, (5, 33, 116), 44, (1, -32, 116), 29)}
REST = dict(s=0, b=(0, 0, -4), t=(-4, 8, 0), h=(0, 0, 0), n=(0, 0, 0), a=(36, -42, 0), w=(36, -24, 0), pull=9, o=(16, -34, 84), g=0, d=16, fl=(14, -13, 0), fr=(-16, 14, 0), l1=(20, 0, 14), e1=30, l2=(20, 0, -14), e2=30, trail=0, far=0)
EASE = {'b': ('BEZIER', 'AUTO'), 'l': ('LINEAR', 'AUTO'), 'i': ('CUBIC', 'EASE_IN'), 'q': ('EXPO', 'EASE_IN'), 'o': ('EXPO', 'EASE_OUT'), 'u': ('CUBIC', 'EASE_OUT'), 'k': ('BACK', 'EASE_OUT'), 'x': ('ELASTIC', 'EASE_OUT'), 'h': ('CONSTANT', 'AUTO'), 's': ('SINE', 'EASE_IN_OUT')}
FEET2 = dict(fl=(8, -11, 0), fr=(-6, 11, 0))

# ---------- The performances ----------
# Each is a list of (seconds, easing toward the next key, what is keyed)
def last_order(a, T, E):
	hit = a + T
	return [(0, 's', REST),
		(a * .62, 'i', dict(b=(-10, 0, -30), t=(-30, 34, 4), h=(6, -22, 0), a=(30, -34, 0), w=(96, -22, 0), g=1, d=18, pull=6, n=(24, -26, 0), fl=(22, -15, 0), fr=(-24, 16, 0))),
		(a, 'u', dict(b=(6, 0, 8), t=(4, 8, 0), a=(-22, 40, 0), w=(20, 84, 0), pull=8, h=(0, 0, 0), fl=(12, -14, 10), fr=(-34, 13, 4), trail=20)),
		(a + T * .48, 'i', dict(b=(10, 0, 74), t=(22, 0, 0), h=(-16, 0, 0), a=(-28, 92, 0), w=(4, 156, 0), n=(-22, 0, 0), fl=(30, -14, 78), fr=(-38, 12, 44), trail=46)),
		(hit - .045, 'l', dict(b=(16, 0, 26), t=(-6, 0, 0), a=(-28, 66, 0), w=(0, 84, 0), fl=(42, -16, 18), fr=(-30, 14, 26))),
		(hit, 'o', dict(b=(22, 0, -36), t=(-46, -4, 0), h=(20, 0, 0), a=(-34, -4, 0), w=(-2, 8, 0), n=(30, 0, 0), pull=0, fl=(50, -17, 0), fr=(-44, 17, 0), trail=-30)),
		(hit + .09, 's', dict(b=(24, 0, -40), t=(-52, -4, 0), w=(-2, 4, 0), trail=10)),
		(hit + .20, 's', dict(b=(20, 0, -34), t=(-42, 0, 0), a=(-32, -14, 0), w=(4, 0, 0), g=1)),
		(E, 'b', dict(REST))]
def nine_goodbyes(a, T, E):
	K = [(0, 's', REST), (a * .8, 'q', dict(b=(-10, 0, -10), t=(2, -30, 0), h=(0, 10, 0), a=(62, 6, 0), w=(34, 2, 0), pull=30, o=(-20, -34, 146), n=(0, 26, 0), fl=(-30, -10, 0), fr=(20, 10, 0)))]
	lift = [6, -12, 14, -4, 20, -20, 8, -8]; side = [0, 6, -7, 9, -4, 4, -9, 5]; n = 9; gap = T / n
	for i in range(8):
		t = a + gap * (i + 1) - .012; deep = i % 3 / 2
		K += [(t - gap * .52, 'i', dict(pull=28, b=(-2 + i, 0, -10 - 2 * deep), t=(0, -36, 0), a=(52 + side[i], lift[i] * .6, 0), w=(37 + side[i], lift[i] * .4, 0))),
			(t, 'u', dict(pull=0, b=(12 + i * 1.6, 0, -16 - 5 * deep), t=(-10, -52, 0), a=(52 + side[i] * .4, lift[i], 0), w=(52 + side[i], lift[i] * .7, 0), fr=(34 + i * 2, 10, 0)))]
	last = a + T
	return K + [(last - .035, 'q', dict(pull=30, b=(2, 0, -14), t=(4, -34, 0))),
		(last + .035, 'o', dict(pull=0, b=(40, 0, -36), t=(-20, -58, 0), h=(8, 22, 0), a=(58, 14, 0), w=(58, 12, 0), n=(10, 52, 0), o=(-44, -30, 122), fr=(74, 10, 0), fl=(-46, -12, 0), trail=26)),
		(last + .14, 's', dict(b=(42, 0, -38), t=(-22, -60, 0), w=(58, 11, 0))),
		(E - .06, 'u', dict(b=(8, 0, -6), t=(-2, 0, 0), h=(0, 0, 0), a=(70, -30, 0), w=(96, -48, 0), o=(10, -26, 104), fl=(10, -12, 0), fr=(-10, 12, 0), n=(4, 10, 0), pull=6)), (E, 'b', dict(REST))]
def red_orbit(a, T, E):
	K = [(0, 's', REST), (a * .85, 'i', dict(s=-46, b=(-6, 0, -26), t=(-22, -34, 0), a=(96, -14, 0), w=(96, -14, 0), o=(-6, -44, 96), fl=(4, -5, 0), fr=(-26, 22, 0), n=(14, 30, 0)))]
	def turn(k): return -46 + 1126 * k
	return K + [(a + T * .30, 's', dict(s=turn(.30), b=(0, 0, -16), t=(-10, -6, 8), a=(86, 10, 0), w=(86, 10, 0), o=(-14, -56, 122), fl=(2, -4, 0), fr=(10, 44, 16), trail=36)),
		(a + T * .52, 's', dict(s=turn(.55), b=(0, 0, 40), t=(-34, 0, 22), a=(80, 26, 0), w=(80, 26, 0), o=(-20, -58, 140), fl=(-26, -16, 52), fr=(-6, 48, 66), trail=54)),
		(a + T * .74, 's', dict(s=turn(.80), b=(0, 0, -34), t=(-30, 0, -6), a=(90, -16, 0), w=(90, -16, 0), o=(10, -46, 74), fl=(2, -4, 0), fr=(4, 62, 4), trail=30)),
		(a + T, 'o', dict(s=1080, b=(14, 0, -22), t=(-24, -34, 0), a=(46, 8, 0), w=(46, 8, 0), o=(-40, -36, 104), fl=(-30, -12, 0), fr=(44, 12, 0), n=(10, 26, 0), trail=-20)),
		(a + T + .14, 's', dict(b=(15, 0, -23), t=(-26, -36, 0))), (E, 'b', dict(REST, s=1080))]
def noon_ready(a, T, E):
	return [(0, 's', REST), (a, 'k', dict(b=(0, 0, -10), t=(-6, 20, 0), h=(0, -10, 0), a=(-92, -46, 0), w=(-164, -22, 0), pull=2, o=(10, -26, 80), n=(-16, -18, 6), fl=(20, -19, 0), fr=(-18, 21, 0))),
		(a + T * .5, 's', dict(b=(0, 0, -13), t=(-8, 24, 0), n=(-24, -22, 9), a=(-94, -42, 0), o=(12, -27, 82))), (a + T, 's', dict(b=(0, 0, -11), t=(-7, 22, 0), n=(-18, -20, 6)))]
def high_noon(a, T, E):	# nobody drew. A touch of the hat
	return noon_ready(a, T, E) + [(a + T + .16, 's', dict(b=(-2, 0, -2), t=(6, 4, 0), o=(17, -8, 158), n=(-20, 6, 0), a=(-40, -60, 0), w=(-60, -50, 0), fl=(12, -13, 0), fr=(-12, 14, 0))), (a + T + .24, 's', dict(n=(8, 6, 0), o=(26, -14, 160))), (E, 'b', dict(REST))]
def high_noon_hit(a, T, E):
	b = a + T
	return noon_ready(a, T, E)[:-1] + [(b - .02, 'l', dict(b=(2, 0, -12), t=(-10, 30, 0), a=(-94, -40, 0), w=(-164, -16, 0), pull=2)),
		(b, 'l', dict(b=(20, 0, -20), t=(-16, 6, 0), h=(4, -12, 0), a=(4, 6, 0), w=(8, 8, 0), pull=0, o=(-10, -32, 96), fl=(44, -15, 0), fr=(-32, 18, 0))),
		(b + .075, 'o', dict(b=(32, 0, -28), t=(-18, 38, -6), h=(6, -26, 0), a=(70, 22, 0), w=(104, 26, 0), n=(4, -34, 0), o=(-34, -34, 92), fl=(56, -14, 0), fr=(-42, 16, 0), trail=34)),
		(b + .17, 's', dict(b=(33, 0, -29), t=(-19, 41, -6), w=(110, 28, 0))),
		(b + .23, 'l', dict(b=(16, 0, -12), t=(0, 14, 0), h=(0, 0, 0), a=(52, -14, 0), w=(52, -40, 0), fl=(26, -14, 0), fr=(-22, 15, 0))), (E - .02, 'b', dict(a=(40, -36, 0), w=(40, -390, 0))), (E, 'b', dict(REST, w=(36, -384, 0)))]
def strike_the_hour(a, T, E):
	K = [(0, 's', REST), (a * .55, 's', dict(b=(-12, 0, -24), t=(-22, 26, 0), h=(8, -16, 0), a=(20, -46, 0), w=(70, -46, 0), g=1, d=30, pull=4, n=(18, -18, 0), fl=(18, -18, 0), fr=(-24, 20, 0))),
		(a, 'u', dict(b=(-4, 0, 4), t=(12, 4, 0), h=(-6, 0, 0), a=(-30, 60, 0), w=(6, 104, 0), fl=(20, -18, 14), n=(-10, 0, 0)))]
	hits = [a + T, a + T + .22, a + T + .44]
	for i, hit in enumerate(hits):
		up = a + T * .5 if not i else hit - .11; high = [40, 22, 52][i]; wide = 1 + .22 * i
		K += [(up, 'i', dict(b=(4 + 6 * i, 0, high), t=(24 + 6 * i, [0, 16, 0][i], 0), h=(-18, 0, 0), a=(-30, 96, 0), w=([0, 20, 0][i], 150 + 8 * i, 0), n=(-20, 0, 0), fl=(26, -18, high + 10), fr=(-22, 19, high * .7 + 4), trail=30)),
			(hit, 'u', dict(b=(12 + 8 * i, 0, -30 - 5 * i), t=(-44 - 5 * i, [0, -14, 0][i], 0), h=(18, 0, 0), a=(-36, -12, 0), w=(-2, -4 + 2 * i, 0), n=(26, 0, 0), fl=(40 * wide, -20 * wide, 0), fr=(-34 * wide, 21 * wide, 0), trail=-26))]
	last = hits[2]
	return K + [(last + .07, 'x', dict(b=(28, 0, -46), t=(-60, 0, 0), w=(-2, 8, 0))), (last + .24, 's', dict(b=(26, 0, -42), t=(-54, 0, 0), a=(-34, -18, 0), w=(2, 2, 0), g=1)), (E, 'b', dict(REST))]
def behind_you(a, T, E):
	hit = a + T
	return [(0, 'i', REST), (a - .02, 'h', dict(b=(-4, 0, -40), t=(-50, 40, 0), h=(14, -20, 0), a=(-20, -50, 0), w=(-70, -20, 0), g=1, d=-24, n=(-20, -20, 0), pull=16, fl=(16, -13, 0), fr=(-20, 14, 0), trail=60)),
		(a, 'o', dict(b=(-4, 0, 2), t=(8, 40, 6), h=(0, -26, 0), a=(60, 34, 0), w=(128, 40, 0), g=0, o=(26, -16, 126), n=(-10, -34, 26), pull=0, fl=(8, -11, 0), fr=(-16, 12, 0), trail=20)),
		(hit - .07, 'i', dict(b=(-7, 0, -4), t=(10, 48, 6), a=(74, 40, 0), w=(146, 42, 0), n=(-12, -42, 28))),
		(hit - .015, 'l', dict(b=(10, 0, -16), t=(-12, 6, 0), a=(10, 6, 0), w=(26, 8, 0), g=1, d=26)),
		(hit + .045, 'o', dict(b=(24, 0, -30), t=(-26, -52, -8), h=(8, 34, 0), a=(-56, -10, 0), w=(-116, -12, 0), n=(6, 44, 0), fl=(46, -15, 0), fr=(-38, 15, 0), trail=44)),
		(hit + .16, 's', dict(b=(25, 0, -31), t=(-28, -56, -8), w=(-124, -14, 0))),
		(E - .08, 's', dict(b=(0, 0, 0), t=(4, 4, 0), h=(0, 0, 0), g=0, a=(20, 10, 0), w=(30, 96, 0), n=(-6, 0, 10), fl=(9, -11, 0), fr=(-9, 11, 0), o=(4, -30, 82))), (E, 'b', dict(REST))]
def reap_the_row(a, T, E):
	return [(0, 's', dict(REST, a=(40, -20, 0), w=(40, 40, 0), o=(0, -90, 160))), (a, 'i', dict(s=60, b=(0, 0, 8), t=(4, 40, 0), a=(78, 6, 0), w=(78, 2, 0), n=(-12, -30, 0), trail=10)),
		(a + T * .25, 's', dict(s=-120, b=(0, 0, 22), t=(-12, 10, 12), a=(84, -8, 0), w=(84, -6, 0), n=(6, 0, 0), trail=40)), (a + T * .5, 's', dict(s=-300, b=(0, 0, 12), t=(-6, 24, -6), a=(80, 4, 0), w=(80, 2, 0))),
		(a + T * .75, 's', dict(s=-480, b=(0, 0, 30), t=(-16, 6, 14), a=(88, -12, 0), w=(88, -10, 0), trail=50)), (a + T, 'u', dict(s=-690, b=(0, 0, 10), t=(-22, -20, 0), a=(20, -14, 0), w=(20, -16, 0), n=(16, 0, 0), trail=10)),
		(a + T + .1, 's', dict(s=-720)), (E, 'b', dict(REST, s=-720, a=(40, -20, 0), w=(40, 40, 0), o=(0, -90, 160)))]
STILL = dict(b=(0, 0, 0), t=(3, 0, 0), h=(0, 0, 0), a=(16, -30, 0), w=(16, 88, 0), pull=10, o=(-15, -6, 86), n=(4, 0, 0), g=0, fl=(3, -8, 0), fr=(-3, 8, 0), trail=0)
def unasked(a, T, E):	# nobody dared. It lowers its eyes
	return [(0, 'u', REST), (a, 'l', STILL), (a + T, 's', STILL), (a + T + .12, 's', dict(n=(-22, 0, 0), t=(-4, 0, 0))), (E, 'b', dict(REST))]
def unasked_hit(a, T, E):
	b = a + T
	return [(0, 'u', REST), (a, 'l', STILL), (b - .02, 'l', STILL),
		(b, 'l', dict(b=(16, 0, -16), t=(-10, -10, 0), h=(2, 12, 0), a=(16, 6, 0), w=(14, 8, 0), pull=0, o=(-6, -36, 110), fr=(30, 11, 0), fl=(-16, -11, 0))),
		(b + .07, 'o', dict(b=(26, 0, -26), t=(-16, -56, 0), h=(6, 40, 0), a=(-44, 0, 0), w=(-92, -2, 0), n=(4, 54, 0), o=(-30, -44, 112), fl=(-30, -12, 0), fr=(52, 12, 0), trail=40)),
		(b + .17, 's', dict(b=(27, 0, -27), t=(-17, -60, 0), w=(-98, -3, 0))), (b + .27, 'l', STILL), (E, 'b', dict(REST))]
def eleven_cuts(a, T, E):
	K = [(0, 's', REST), (a * .85, 'i', dict(b=(-6, 0, -14), t=(8, 0, 0), a=(-62, 34, 0), w=(-88, 40, 0), o=(20, 26, 136), l1=(84, 40, 0), e1=60, l2=(84, -40, 0), e2=60, pull=10, n=(-12, 0, 0), fl=(18, -15, 0), fr=(-16, 16, 0)))]
	n = 11; gap = T / n; high = [30, -14, 12, 40, -22, 6, 26, -10]
	for i in range(8):
		m = 1 if i % 2 else -1; t = a + gap * (i + 1)	# right, then left, the lower pair a beat behind
		K.append((t, 'u', dict(b=(4 + i * 2, 5 * m, -12 - 6 * (i % 2)), t=(-14, 34 * -m, 7 * m), h=(4, 22 * m, 0), a=(84 * -m if m > 0 else 78, high[i], 0), w=(112 * -m, high[i] * .8, 0), o=((34, -10, 100 + high[i]) if m < 0 else (-6, -58, 118 - high[i])),
			l1=(70 + high[i], -52 * m, 0), e1=8 if m > 0 else 64, l2=(70 - high[i], -52 * m, 0), e2=64 if m > 0 else 8, n=(6, 24 * m, 0), pull=2, fl=(18 + (18 if m > 0 else 0), -15, 0), fr=(-16 + (22 if m < 0 else 0), 16, 0))))
	t = a + gap * 8
	return K + [(t + .06, 'i', dict(s=0, b=(8, 0, -24), t=(-10, 30, 0), h=(0, 0, 0))), (a + T - .03, 'l', dict(s=-330, b=(18, 0, 24), t=(-4, 0, 0), a=(82, 14, 0), w=(86, 10, 0), o=(-4, -60, 126), l1=(84, -70, 0), e1=6, l2=(84, 70, 0), e2=6, fl=(10, -16, 26), fr=(-12, 18, 34), trail=50, n=(0, 0, 0))),
		(a + T + .05, 'o', dict(s=-360, b=(24, 0, -32), t=(-34, 0, 0), h=(12, 0, 0), a=(-52, -8, 0), w=(-64, -16, 0), o=(30, 22, 92), l1=(56, 50, 0), e1=30, l2=(56, -50, 0), e2=30, fl=(44, -20, 0), fr=(-36, 22, 0), n=(24, 0, 0), trail=-20)),
		(a + T + .16, 's', dict(b=(25, 0, -33), t=(-36, 0, 0))), (E, 'b', dict(REST, s=-360))]
def full_throttle(a, T, E):
	K = [(0, 's', REST), (a * .4, 'i', dict(b=(-4, 0, -14), t=(-18, 14, 0), a=(-20, -34, 0), w=(4, -20, 0), pull=8, o=(30, 6, 88), n=(18, 0, 0), fl=(20, -18, 0), fr=(-20, 19, 0))),
		(a * .85, 'x', dict(t=(14, 40, 0), h=(0, -20, 0), b=(-8, 0, -16), o=(-26, -46, 126), w=(10, 6, 0), n=(-16, -30, 0)))]
	turns = 1440; end = a + T
	for i in range(1, 9):
		k = i / 8; up = 1 if i % 2 else -1
		K.append((a + T * k * .97, 'l' if i < 8 else 'i', dict(s=turns * (k ** 1.25), b=(-9, 0, -20 + 5 * up), t=(16, 6, -7 * up), a=(-22, 2 + 7 * up, 0), w=(2, 2 + 12 * up, 0), g=1, d=20, pull=0, n=(-12, 0, 0), h=(-6, 0, 0), fl=(3, -5 - (up > 0) * 16, (up > 0) * 11), fr=(3, 5 + (up < 0) * 16, (up < 0) * 11), trail=48)))
	K += [(end + .06, 'l', dict(s=turns, b=(18, 0, -34), t=(-40, 0, 0), h=(16, 0, 0), a=(-32, -12, 0), w=(0, 0, 0), n=(24, 0, 0), fl=(42, -19, 0), fr=(-36, 20, 0), trail=-10))]
	for i in range(5): K.append((end + .085 + i * .022, 'l', dict(t=(-40 + (3 if i % 2 else -3), 0, 0), w=(3 if i % 2 else -3, 4 - i % 2 * 5, 0), a=(-32, -12 + i % 2 * 5, 0))))	# the teeth bite and kick
	return K + [(E, 'b', dict(REST, s=turns))]
def she_dances(a, T, E):	# he leads an empty pair of arms. She cuts everything round them
	frame = dict(o=(30, -50, 128), l2=(66, -4, -46), e2=74, n=(8, -20, 0)); K = [(0, 's', dict(REST, a=(20, 0, 0), w=(20, 0, 0))), (a, 's', dict(frame, s=0, b=(0, 0, 2), t=(6, 0, 0), a=(60, 26, 0), w=(60, 26, 0), far=20))]
	yaw = [-70, 58, -36, 74, -60, 24]; lift = [16, -8, 30, 4, -14, 38]
	for i in range(6):
		k = (i + 1) / 7; t = a + T * k; tip = 1 if i % 2 else -1
		K += [(t - T / 14, 's', dict(far=60, b=(0, 0, 5))), (t, 's', dict(frame, s=0 if i == 5 else 360 * k, b=(4 * tip, 0, -3), t=(5, 0, 9 * tip), h=(0, 8 * tip, 0), a=(yaw[i], lift[i], 0), w=(yaw[i], lift[i], 0), far=190, fl=(12 * tip, -10, 0 if tip > 0 else 6), fr=(-12 * tip, 10, 6 if tip > 0 else 0), trail=24))]
	for i, (t, e, q) in enumerate(K):
		if 's' in q and t > a: q['s'] = 360 * min(1, (t - a) / (T * 6 / 7))
	hit = a + T
	return K + [(hit - .03, 'q', dict(s=360, t=(12, 24, 0), l2=(150, 0, -20), e2=20, o=(-10, -48, 110), a=(0, 60, 0), w=(0, 60, 0), far=70)),
		(hit + .05, 'o', dict(b=(14, 0, -12), t=(-14, -20, 0), l2=(62, 24, 0), e2=4, a=(8, -8, 0), w=(8, -8, 0), far=230, fl=(-20, -11, 0), fr=(30, 11, 0), n=(4, 14, 0), trail=30)),
		(hit + .16, 's', dict(b=(-2, 0, -14), t=(-48, 0, 0), h=(34, 0, 0), l2=(46, 56, 0), e2=92, o=(-36, -44, 96), n=(-20, 0, 0), far=0, fl=(-18, -9, 0), fr=(16, 9, 0))), (E, 'b', dict(REST, s=360, a=(20, 0, 0), w=(20, 0, 0)))]
def weigh_anchor(a, T, E):
	hit = a + T
	return [(0, 's', REST), (a * .28, 's', dict(b=(-14, 0, -36), t=(-38, 16, 0), h=(20, -8, 0), a=(-20, -52, 0), w=(20, -44, 0), g=1, d=26, pull=0, n=(24, 0, 0), fl=(20, -22, 0), fr=(-22, 23, 0))),
		(a * .46, 'i', dict(b=(-18, 0, -40), t=(-30, 20, 0), w=(24, -46, 0))),	# it does not want to move
		(a * .74, 's', dict(b=(-12, 0, -18), t=(6, 8, -5), a=(-28, 22, 0), w=(6, 26, 0), h=(0, 0, 0), n=(-8, 0, 0))), (a * .88, 's', dict(b=(-16, 0, -14), t=(16, -4, 6), a=(-30, 60, 0), w=(-4, 82, 0), fl=(12, -22, 0), fr=(-32, 24, 0))),
		(a, 'i', dict(b=(-14, 0, -30), t=(10, 0, 0), a=(-30, 84, 0), w=(0, 120, 0))),
		(a + T * .5, 'i', dict(b=(8, 0, 62), t=(28, 0, 0), h=(-22, 0, 0), a=(-30, 100, 0), w=(0, 162, 0), n=(-26, 0, 0), fl=(24, -20, 62), fr=(-40, 20, 36), trail=46)),
		(hit - .045, 'l', dict(b=(20, 0, 22), t=(-4, 0, 0), a=(-32, 66, 0), w=(0, 80, 0), fl=(42, -22, 16), fr=(-30, 22, 24))),
		(hit, 'o', dict(b=(28, 0, -40), t=(-52, 0, 0), h=(24, 0, 0), a=(-36, -4, 0), w=(0, 6, 0), n=(34, 0, 0), fl=(56, -24, 0), fr=(-46, 24, 0), trail=-34)),
		(hit + .06, 'x', dict(b=(30, 0, -46), t=(-62, 0, 0), w=(0, 14, 0))), (hit + .28, 's', dict(b=(26, 0, -40), t=(-52, 0, 0), a=(-34, -16, 0), w=(4, 2, 0), n=(10, 0, 0), g=1)), (E, 'b', dict(REST))]
CLIPS = {'LastOrder': last_order, 'NineGoodbyes': nine_goodbyes, 'RedOrbit': red_orbit, 'HighNoon': high_noon, 'HighNoonHit': high_noon_hit, 'StrikeTheHour': strike_the_hour, 'BehindYou': behind_you, 'ReapTheRow': reap_the_row,
	'Unasked': unasked, 'UnaskedHit': unasked_hit, 'ElevenCuts': eleven_cuts, 'FullThrottle': full_throttle, 'SheDances': she_dances, 'WeighAnchor': weigh_anchor}
row = lambda c: c[:-3] if c.endswith('Hit') else c
def times(c): r = ARTS[row(c)]; return float(r['CastAt']), float(r['Time']), float(r['CastTime'])

# ---------- The rig ----------
flip = lambda p: Vector((p[0], -p[1], p[2]))	# Blender's Y is the fighter's left
TURNS = {'t': 'trunk', 'h': 'hips', 'n': 'head', 'a': 'arm', 'w': 'weapon', 'l1': 'lower.L', 'l2': 'lower.R'}; PLACES = {'b': 'trunk', 'o': 'hand.L', 'fl': 'foot.L', 'fr': 'foot.R'}
def rig(c):
	half, shoulder, reach, other, upper = BODY[row(c)]; arm = bpy.data.armatures.new(c); ob = bpy.data.objects.new(c, arm); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob; bpy.ops.object.mode_set(mode='EDIT')
	def bone(n, at, up=None, to=None):	# controls lie along Y without a roll, so their own axes are the world's
		b = arm.edit_bones.new(n); b.head = flip(at); b.tail = flip(to) if to else b.head + Vector((0, 8, 0)); b.roll = 0; b.use_connect = False
		if up: b.parent = arm.edit_bones[up]
		return b
	bone('spin', (0, 0, 0)); bone('trunk', (0, 0, 72), 'spin'); bone('hips', (0, 0, 72), 'trunk'); bone('head', (1, 0, 138), 'trunk'); bone('arm', shoulder, 'trunk'); bone('grasp', (shoulder[0] + reach, shoulder[1], shoulder[2]), 'arm'); bone('weapon', (shoulder[0] + reach, shoulder[1], shoulder[2]), 'trunk'); bone('second', (shoulder[0] + reach + 16, shoulder[1], shoulder[2]), 'weapon')
	bone('hand.L', (0, 0, 0), 'trunk'); bone('lower.L', (4, -26, 100), 'trunk'); bone('lower.R', (4, 26, 100), 'trunk')
	for s, m in (('L', -1), ('R', 1)):
		bone('foot.' + s, (0, 0, 0), 'spin'); bone('knee.' + s, (90, 0, 40), 'foot.' + s); bone('thigh.' + s, (0, half * m, 72), 'trunk', (1, half * m, 36)); bone('shin.' + s, (1, half * m, 36), 'thigh.' + s, (0, half * m, -1))
	bone('upperarm.L', other, 'trunk', (other[0] - 1, other[1] - 1, other[2] - upper)); bone('forearm.L', (other[0] - 1, other[1] - 1, other[2] - upper), 'upperarm.L', (other[0], other[1], other[2] - upper - 27)); bone('elbow.L', (other[0] - 60, other[1] - 70, other[2] - 70), 'trunk')
	bpy.ops.object.mode_set(mode='POSE'); B = ob.pose.bones
	for b in B: b.rotation_mode = 'XYZ'
	def rule(n, kind, target, **k):
		q = B[n].constraints.new(kind); q.target = ob; q.subtarget = target
		for a, v in k.items(): setattr(q, a, v)
	rule('weapon', 'COPY_LOCATION', 'grasp'); rule('hand.L', 'COPY_LOCATION', 'second', name='hold')
	for s in 'LR': rule('shin.' + s, 'IK', 'foot.' + s, chain_count=2, pole_target=ob, pole_subtarget='knee.' + s, pole_angle=0, use_stretch=False)
	rule('forearm.L', 'IK', 'hand.L', chain_count=2, pole_target=ob, pole_subtarget='elbow.L', pole_angle=0, use_stretch=False)
	for n in ('pull', 'trail', 'far'): ob[n] = 0.0
	return ob
def curves(ob): return [f for l in ob.animation_data.action.layers for s in l.strips for b in s.channelbags for f in b.fcurves]
def perform(c):
	ob = rig(c); B = ob.pose.bones; a, T, E = times(c); ob.animation_data_create(); ob.animation_data.action = bpy.data.actions.new(c); easing = {}
	for t, e, keys in sorted(CLIPS[c](a, T, E), key=lambda k: k[0]):
		for ch, v in keys.items():
			# The hips start a blow, the shoulders follow, the head and the free hand come last
			late = {'h': -.012, 't': -.008, 'n': .018, 'trail': .03}.get(ch, 0) if 0 < t < E - .001 and not c.endswith('Hit') else 0; f = 1 + (t + late) * FPS; put = lambda o, path, i=-1: (o.keyframe_insert(path, index=i, frame=f), easing.__setitem__((path if o is ob else o.path_from_id(path), round(f, 3)), e))
			if ch in PLACES: b = B[PLACES[ch]]; b.location = flip(v); put(b, 'location')
			if ch in TURNS: b = B[TURNS[ch]]; b.rotation_euler = [math.radians(q) for q in (v[2], -v[0] if ch in 'thn' or ch[0] == 'l' else -v[1], -v[1] if ch in 'thn' or ch[0] == 'l' else -v[0])]; put(b, 'rotation_euler')
			if ch == 's': B['spin'].rotation_euler = (0, 0, -math.radians(v)); put(B['spin'], 'rotation_euler')
			if ch == 'g': q = B['hand.L'].constraints['hold']; q.influence = v; put(q, 'influence')
			if ch == 'd': B['second'].location = (v - 16, 0, 0); put(B['second'], 'location')
			if ch == 'pull': B['grasp'].location = (-v, 0, 0); put(B['grasp'], 'location'); ob['pull'] = float(v); put(ob, '["pull"]')
			if ch in ('trail', 'far'): ob[ch] = float(v); put(ob, '["%s"]' % ch)
			if ch in ('e1', 'e2'): b = B['lower.L' if ch == 'e1' else 'lower.R']; b.scale = (1 + v / 1000, 1, 1); put(b, 'scale')	# how far the lower elbows bend rides on scale
	for f in curves(ob):
		for k in f.keyframe_points:
			e = easing.get((f.data_path, round(k.co.x, 3))) or easing.get((f.data_path.replace("'", '"'), round(k.co.x, 3))) or 'b'
			k.interpolation, k.easing = EASE[e]; k.handle_left_type = k.handle_right_type = 'AUTO_CLAMPED'
			if e == 'x': k.period = 9; k.amplitude = .4
			if e == 'k': k.back = 1.1
		f.update()
	bpy.ops.object.mode_set(mode='OBJECT'); return ob

# ---------- The bake ----------
def axes(M): return [flip(M.col[0]), -flip(M.col[1]), flip(M.col[2])]	# forward, right, up in the game's terms
def turn(X, Y, Z):	# Unreal's pitch, yaw and roll
	X, Y, Z = X.normalized(), Y.normalized(), Z.normalized(); yaw = math.atan2(X.y, X.x); pitch = math.atan2(X.z, math.hypot(X.x, X.y)); S = Vector((-math.sin(yaw), math.cos(yaw), 0)); return [math.degrees(v) for v in (pitch, yaw, math.atan2(Z.dot(S), Y.dot(S)))]
def limb(root, joint, end, R, fold):	# a hanging limb as a turn of its first bone and the bend of the second
	inv = R.transposed(); A = (inv @ (joint - root)).normalized(); B = (inv @ (end - joint)).normalized(); Z = -A; bend = math.degrees(math.acos(max(-1, min(1, A.dot(B)))))
	side = B - A * A.dot(B); X = side.normalized() * fold if side.length > .02 else Vector((1, 0, 0)); X = (X - Z * X.dot(Z)).normalized(); return turn(X, Z.cross(X), Z) + [fold * bend]
CHANNELS = 'body x y z, body pitch yaw roll, left leg and knee, right leg and knee, head, weapon arm yaw pitch, pull, weapon pitch yaw roll, left arm and elbow, lower left arm and elbow, lower right arm and elbow, hips, cloth, reach'
def bake(ob):
	ob.animation_data.action = bpy.data.actions[ob.name]; ob.animation_data.action_slot = ob.animation_data.action.slots[0]; E = times(ob.name)[2]; out = []; scene = bpy.context.scene
	for i in range(int(math.ceil(E * FPS)) + 1):
		scene.frame_set(1 + i); q = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); B = q.pose.bones; at = lambda n: flip(B[n].head); to = lambda n: flip(B[n].tail)
		def rot(n): X, Y, Z = axes(B[n].matrix.to_3x3().normalized()); return Matrix((X, Y, Z)).transposed()
		R = rot('trunk'); inv = R.transposed(); local = lambda n: turn(*[inv @ v for v in rot(n).transposed()]); hip = at('trunk'); body = hip - R @ Vector((0, 0, 72)); arm = local('arm'); low = [round((B[n].matrix_basis.to_scale().x - 1) * 1000, 1) for n in ('lower.L', 'lower.R')]
		v = [*body, *turn(*R.transposed()), *limb(at('thigh.L'), at('shin.L'), to('shin.L'), R, -1), *limb(at('thigh.R'), at('shin.R'), to('shin.R'), R, -1), *local('head'), arm[1], arm[0], q['pull'], *local('weapon'), *limb(at('upperarm.L'), at('forearm.L'), to('forearm.L'), R, 1), *local('lower.L'), low[0], *local('lower.R'), low[1], *local('hips'), q['trail'], q['far']]
		out.append([max(-32767, min(32767, int(round(x * 10)))) for x in v])
	return out
def main():
	back = '--from-blend' in sys.argv
	if back: bpy.ops.wm.open_mainfile(filepath=BLEND)
	else:
		bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = FPS
		for c in CLIPS: perform(c)
	bpy.context.scene.render.fps = FPS; lines = ['// Made by Tools/Blender/arts.py. Do not edit: change the actions in Art/Blender/WeaponArts.blend or the keys in that script, and run it again.', '// Tenths of a degree or of a centimeter: ' + CHANNELS, 'static constexpr int ActFps = %d;' % FPS]; clips = []; rows = []
	for c in CLIPS: F = bake(bpy.data.objects[c]); clips.append('{ "%s", %d, %d }' % (c, len(rows), len(F))); rows += F
	lines += ['static constexpr int ActChannels = %d;' % len(rows[0]), 'static const short ActFrames[][ActChannels] =', '{'] + ['	{ ' + ', '.join(map(str, r)) + ' },' for r in rows] + ['};', 'static const struct { const char* Name; int First, Count; } Acts[] = { ' + ', '.join(clips) + ' };', '']
	open(P + 'Source/BellOfAshEvolution/Private/EvoActs.inl', 'w').write('\n'.join(lines)); print(len(clips), 'arts,', len(rows), 'frames,', len(rows[0]), 'channels')
	if not back:
		for i, c in enumerate(CLIPS): bpy.data.objects[c].hide_set(i > 0)
		bpy.context.scene.frame_end = 100; os.makedirs(os.path.dirname(BLEND), exist_ok=True); bpy.context.preferences.filepaths.save_version = 0; bpy.ops.wm.save_as_mainfile(filepath=BLEND, compress=True)
main()
