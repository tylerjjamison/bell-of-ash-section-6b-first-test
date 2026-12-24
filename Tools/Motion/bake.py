# Turns track.py's numbers into Private/EvoMotion.inl, which the game plays back on its own skeleton.
# Usage: python3 bake.py <EvoMotion.inl> <second the tracking starts at> <tracked.npy> [more.npy, in order]
import sys, numpy as np
from scipy.signal import savgol_filter
out, T0 = sys.argv[1], float(sys.argv[2])
R = np.concatenate([np.load(f)[:, :, :3] for f in sys.argv[3:]]); FPS = 30
for j in range(33):
    for c in range(3):
        x = R[:, j, c]; bad = np.isnan(x); x[bad] = np.interp(np.flatnonzero(bad), np.flatnonzero(~bad), x[~bad])
# The video is a mirrored selfie, so the tracker's left is the fighter's right. X ahead, Y to their right, Z up.
P = np.stack([-R[:, :, 2], R[:, :, 0], -R[:, :, 1]], -1)
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-6)
# In a fast spin the tracker mixes up the two legs. Keep whichever reading moves on from the last frame.
legs, swap = [23, 25, 27], [24, 26, 28]; ax = unit(P[:, 11] - P[:, 12]); fixed = 0
for i in range(1, len(P)):
    a, b = P[i, legs].copy(), P[i, swap].copy()
    def cost(r, l): return np.linalg.norm(r - P[i - 1, legs], axis=1).sum() + np.linalg.norm(l - P[i - 1, swap], axis=1).sum() - 1.2 * np.dot(unit(r[0] - l[0]), ax[i])
    if cost(b, a) < cost(a, b) - .25: P[i, legs], P[i, swap] = b, a; fixed += 1
P = savgol_filter(P, 7, 2, axis=0)
mid = lambda a, b: (P[:, a] + P[:, b]) / 2
hip, chest, head = mid(23, 24), mid(11, 12), mid(7, 8); hand = lambda w, f: P[:, w] * .6 + P[:, f] * .4
D = unit(np.stack([P[:, 23] - P[:, 24], chest - hip, P[:, 11] - P[:, 12], head - chest, P[:, 0] - head,
    P[:, 14] - P[:, 12], hand(16, 20) - P[:, 14], P[:, 13] - P[:, 11], hand(15, 19) - P[:, 13],
    P[:, 26] - P[:, 24], P[:, 28] - P[:, 26], P[:, 25] - P[:, 23], P[:, 27] - P[:, 25]], 1))
at = lambda t: int(round((t - T0) * FPS))
def turn(d, deg):
    a = np.radians(deg)[:, None]; c, s = np.cos(a), np.sin(a); return np.stack([d[..., 0] * c - d[..., 1] * s, d[..., 0] * s + d[..., 1] * c, d[..., 2]], -1)
ease = lambda k: (lambda k: k * k * (3 - 2 * k))(np.clip(k, 0, 1))
# name, from, to, the blow starts, the blow ends (seconds in the video), degrees to turn so that the blow faces forward, whole spins
CLIPS = [('Idle', 116.6, 118.6, 0, 0, 0, 0), ('Light1', 119.33, 120.0, 119.5, 119.72, 0, 0), ('Light2', 185.93, 186.7, 186.1, 186.33, 0, 0),
    ('Light3', 124.95, 126.05, 125.25, 125.5, 'foot', 0), ('Heavy', 150.75, 152.0, 151.15, 151.42, 'foot', -1), ('Cast', 194.15, 195.0, 194.4, 194.55, 0, 0),
    ('Guard', 120.2, 120.24, 0, 0, 0, 0), ('Drink', 178.3, 178.34, 0, 0, 0, 0), ('Hurt', 127.75, 127.79, 0, 0, 0, 0)]
rows, table = [], []
for name, a, b, s, e, deg, spins in CLIPS:
    d = D[at(a):at(b) + 1].copy(); t = np.arange(len(d)); A, B = max(0, at(s) - at(a)) if s else 0, at(e) - at(a) if e else 0
    if deg == 'foot':
        leg = d[:, 11] + d[:, 12]; k = A + int(np.argmax(np.linalg.norm(leg[A:B + 4, :2], axis=1))); deg = -np.degrees(np.arctan2(leg[k, 1], leg[k, 0])); print(name, 'turned %.0f' % deg, 'foot height', np.round(leg[k, 2], 2))
    if deg or spins: d = turn(d, deg * ease(t / max(A, 1)) * (1 - ease((t - B - 3) / max(1, len(d) - B - 4))) + 360 * spins * ease(t / max(B, 1)))
    table.append((name, len(rows), len(d), FPS, A, B)); rows += list(d)
table.append(('Routine', len(rows), len(D[at(115.5):at(206.5):2]), FPS // 2, 0, 0)); rows += list(D[at(115.5):at(206.5):2])
q = np.clip(np.round(unit(np.array(rows)) * 127), -127, 127).astype(int)
with open(out, 'w') as f:
    f.write('// Made by Tools/Motion/bake.py from a filmed performance. Thirteen directions a frame, 127 to the unit.\n')
    f.write('static const FClip Clips[] = {\n' + ''.join('\t{ "%s", %d, %d, %d, %d, %d },\n' % c for c in table) + '};\n')
    f.write('static const signed char Frames[][39] = {\n' + ''.join('{' + ','.join(map(str, r.ravel())) + '},\n' for r in q) + '};\n')
print(len(q), 'frames,', fixed, 'leg swaps mended')
