# Bell of Ash on the Mac

You need Unreal Engine 5.9 and Xcode (open Xcode once so it finishes installing).

1. Unzip this folder somewhere simple, such as your home folder.
2. Close Unreal if it is open.
3. In Terminal, type `bash ` (with the space), drag `Build-Mac.command` in, and press Return.

It builds the game, tests it, plays by itself for 70 seconds (two bosses, then the road), and opens Unreal. Press **Play**.
If it stops, it prints a short block of text. That block is all Claude needs.

To save your Claude usage, open Claude Code in this folder and paste only this:

> Read MAC-START.md. Run `bash Build-Mac.command`. If it stops, fix only the errors it prints, then run it again until all four steps pass. Do not redesign, rename or refactor anything, and do not read files that the errors do not name. If this folder is a git clone, commit to this branch once it passes.

## For Claude on the Mac
- The fight rules are plain C++ (`BoaRules.cpp`, `BoaRoute.inl`) and pass their tests. Compile errors will most likely be in the Unreal side: `BoaGame.cpp`, `BoaGameJourney.inl`, `BoaTables.cpp/.h`, `EvoVisuals.cpp`. All are in `Plugins/BellOfAshEvolution/Source/BellOfAshEvolution`.
- This side was checked only against a stand-in for Unreal's headers, never in the real engine.
- `Tools/Reveal/cut.py` cuts pieces out of `BoaGame.cpp`, `BoaGame.h` and `EvoVisuals.cpp` for the browser version. Do not move the comment lines and function names it searches for.
- A table column without a matching field in `BoaTables.h` stops the game from loading, so change both together.
- Your own project: `bash Build-Mac.command /path/to/YourProject.uproject` backs it up first.

## What is in the Unreal version
- All 21 fighters, their dodges, spells, weapon arts (**G**) and evolutions.
- The journey: the graves, the bell, the bridge, the Forgotten Jailer. Rest at an ember to raise stats, take powers or change fighter. Oru's contracts, the buried box, and the Shrimp's duel at the dry well. It saves by itself in `Saved/BellOfAsh`.
- **M** at a resting place changes between the journey and single boss fights.

## What is not in it yet
- The Blender bodies, the picture worlds, the short film scenes, the voices and the recordings are only in the browser version. Unreal still uses the older sculpted bodies.
- All 21 fighters are open from the start; nobody has to be found.
- The open world with several regions is being built on the branch `claude/open-world`. It does not build yet.
