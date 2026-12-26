# The twenty fighters

- `BellOfAsh_Cast.blend`: everyone in one Blender file, each in a collection of their own. Press space to see them breathe. The run is there too: pick a rig, open the Nonlinear Animation editor, untick Idle and tick Run. Made with Blender 5.3.
- `*.glb`: one file per fighter, with textures, skeleton, Idle and Run, for Unreal or a browser.
- The first fifteen follow the roster pictures. Fourswarm, Manishe, Asheladd, the Glass Cantor and Old Hundredweight have no picture, so they follow the game's own shapes and words.
- They are built by `Tools/Blender`: `kit.py` holds the shared pieces, `cast.py`, `cast2.py` and `cast3.py` hold the fighters.
  - One fighter: `python cast.py <folder> King` (add `nobake` for a quick look without textures).
  - The line-up: `python lineup.py <folder of .blend files> <out.blend> [picture.png]`.
- The game does not use these yet.
