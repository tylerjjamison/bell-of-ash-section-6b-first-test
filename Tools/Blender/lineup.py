# Puts all twenty-one fighters into one Blender file, in two rows, each in its own collection. Usage: python lineup.py <folder of .blend files> <out.blend> [picture.png]
import bpy, sys
from math import radians
from mathutils import Vector
A = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
FRONT = 'Unbroken Zenks Shrimp Curseborn Squalaef Ranger Deprived Lamplighter Asheladd Cantor Squirrel'.split(); BACK = 'Villain Fourswarm Keeper Sovereign Saint King Ape Oracle Manishe Hundredweight'.split()
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
for row, names in enumerate((FRONT, BACK)):
	for i, n in enumerate(names):
		with bpy.data.libraries.load(f'{A[0]}/{n}.blend') as (src, dst): dst.objects = src.objects
		c = bpy.data.collections.new(n); S.collection.children.link(c)
		for o in dst.objects:
			if o and o.type in ('MESH', 'ARMATURE'):
				c.objects.link(o); o.name = n if o.type == 'MESH' else n + 'Rig'
				if o.type == 'ARMATURE':
					o.location = (-2.5 * row, (i - (5 if row == 0 else 4.5)) * (1.45 if row == 0 else 1.95), 0)
					for t in o.animation_data.nla_tracks: t.mute = not t.name.startswith('Idle')
		# each fighter keeps its own materials: Steel on one is not Steel on another
		for o in c.objects:
			if o.type == 'MESH':
				for s in o.material_slots: s.material.name = f'{n}_{s.material.name.split(".")[0]}'
S.render.fps = 30; S.frame_start, S.frame_end = 0, 89
w = bpy.data.worlds.new('Hall'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.09, .085, .13, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.1
bpy.ops.mesh.primitive_plane_add(size=80); f = bpy.context.object; f.name = 'Floor'; m = bpy.data.materials.new('Floor'); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (.035, .032, .045, 1); b.inputs['Roughness'].default_value = .5; f.data.materials.append(m)
def lamp(at, aim, size, power, col): l = bpy.data.lights.new('Light', 'AREA'); l.size = size; l.energy = power; l.color = col; o = bpy.data.objects.new('Light', l); S.collection.objects.link(o); o.location = at; o.rotation_euler = (Vector(aim) - o.location).to_track_quat('-Z', 'Y').to_euler()
for y in (-7, 0, 7): lamp((7, y, 5.5), (-1, y, 1), 3.5, 700, (1, .88, .74)); lamp((-7, y + 2, 5), (-1, y, 1.2), 3, 800, (1, .5, .25) if y else (.55, .65, 1))
cam = bpy.data.objects.new('Camera', bpy.data.cameras.new('Camera')); S.collection.objects.link(cam); S.camera = cam; cam.location = (21, 0, 3.2); cam.data.lens = 44; cam.rotation_euler = (Vector((-1, 0, 1.42)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = 24; S.cycles.use_denoising = True; S.render.resolution_x, S.render.resolution_y = 2600, 860; S.frame_set(0)
bpy.ops.wm.save_as_mainfile(filepath=A[1], compress=True)
if len(A) > 2: S.render.filepath = A[2]; bpy.ops.render.render(write_still=True)
