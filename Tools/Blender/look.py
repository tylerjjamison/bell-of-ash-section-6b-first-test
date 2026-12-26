# Draws the model. Usage: python look.py <fighter.blend> <out.png> <Idle or Run> <frame> <turn, degrees> [width height samples height-of-aim-cm lens distance-m]
import bpy, sys
from math import radians, sin, cos
from mathutils import Vector
A = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
f, out, act, frames, turns = A[:5]; W, H, N, Z, LENS, D = [float(x) for x in A[5:]] + [900, 1200, 40, 98, 60, 6.2][len(A) - 5:]
bpy.ops.wm.open_mainfile(filepath=f); S = bpy.context.scene; rig = next((o for o in S.objects if o.type == 'ARMATURE'), None)
if rig:
	for t in rig.animation_data.nla_tracks: t.mute = t.name != act
S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = int(N); S.cycles.use_denoising = True; S.render.resolution_x, S.render.resolution_y = int(W), int(H); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.055, .05, .085, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.1
bpy.ops.mesh.primitive_plane_add(size=60); g = bpy.context.object; m = bpy.data.materials.new('floor'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.07, .06, .085, 1); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .7; g.data.materials.append(m)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); S.collection.objects.link(cam); S.camera = cam; cam.data.lens = LENS
P = bpy.data.objects.new('pivot', None); S.collection.objects.link(P)
def lamp(at, size, power, col): l = bpy.data.lights.new('l', 'AREA'); l.size = size; l.energy = power; l.color = col; o = bpy.data.objects.new('l', l); S.collection.objects.link(o); o.location = at; o.rotation_euler = (Vector((0, 0, 1)) - o.location).to_track_quat('-Z', 'Y').to_euler(); o.parent = P
lamp((3.2, -2.6, 3.4), 1.6, 330, (1, .86, .7)); lamp((2.4, 3.4, 1.6), 2.5, 75, (.6, .7, 1)); lamp((-3, 1.6, 3), 1.4, 380, (1, .5, .25)); lamp((-2.6, -2.8, 2.2), 1.4, 170, (.55, .65, 1))
i = 0
for fr in frames.split(','):
	for t in turns.split(','):
		a = radians(float(t)); P.rotation_euler.z = a; cam.location = (cos(a) * D, sin(a) * D, Z / 100 + .5); cam.rotation_euler = (Vector((0, 0, Z / 100)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
		S.frame_set(int(fr)); S.render.filepath = out.replace('.png', f'_{i:03d}.png'); bpy.ops.render.render(write_still=True); i += 1
