# Bell of Ash in Unreal

The first slice of the native port of version 17.3: **The Unbroken or the Zenks Pirate against Ossric, the Bellwarden**. It has stamina, dodge, parry, lock-on, magic, a quick shot, flasks and Ossric's three phases. The browser and Godot versions are separate and are not touched.

**Status:** the fight rules match the browser game frame for frame. The Unreal side has not yet been compiled or played on a Mac.

## Run it on a Mac
1. Install Unreal Engine 5.9 and Xcode, and open Xcode once.
2. Open Terminal and type `bash ` with a space after it.
3. Drag `Build-Mac.command` into the window.
4. To put the game in your own project, type a space and drag your `.uproject` in too. Your project is copied to a backup folder beside it first.
5. Press Return.

It builds the game, tests the rules inside Unreal, makes the Blueprints and level, plays by itself for 70 seconds, then opens Unreal. If a step fails, it prints what to paste to Claude.

On Windows, open the `.uproject`, say **Yes** to rebuilding, and press **Play**.

## Controls
| | Keyboard and mouse | Controller |
|---|---|---|
| Move, camera | WASD, mouse | Sticks |
| Attack, strong attack | Left click, right click | RB, RT |
| Guard, parry if timed | Shift | LB |
| Dodge, hold to sprint | Space | B |
| Lock on | Q or middle click | Click right stick |
| Magic: Held Breath or Gale Step | X | X |
| Shoot | R | Click left stick |
| Flask | F | Y |
| Rest at the lantern | E | A |
| Change class, change build (at the lantern) | C, V | D-pad up, down |
| Watch a playtester | P | |

A gold edge on the floor can be parried. Roll through a red one.

## Make it yours
The setup step puts these in `/Game/BellOfAsh`, and never replaces one that already exists:
- **BP_BoaPawn**: difficulty, your own hero and boss looks, and *On Combat Moment*, which fires on hits, parries, phases and more.
- **BP_HeroLook, BP_OssricLook**: empty Blueprints for your own models. Choose them in BP_BoaPawn when they are ready.
- **BP_BoaGameMode** and **L_BellOfAsh**: the rules and level to play. Turn off *Build Arena* in BP_BoaPawn to use a level of your own.

### Classes and builds
- **The Unbroken** (Stillness): greatsword, a wider parry window, and Held Breath, which slows the world.
- **Zenks Pirate** (Wind): a fast rapier that is deadly from behind or after a parry, quicker feet, cheaper rolls, and Gale Step, an untouchable dash that cuts.

A build adds 10 points to a class. Strength raises weapon damage. Intelligence raises magic damage, and each point above 10 also adds focus, a longer Held Breath and stronger blows while it is held. **Fresh** adds nothing and is the same fight as 17.3. The numbers are in `DT_BoaClasses`, `DT_BoaWeapons` and `DT_BoaBuilds`.

### Playtesters
Six simulated players fight with their own reflexes, nerve and habits, and learn from each death: The Newcomer, The Reckless, The Patient, The Duelist, The Caster and The Veteran. Press **P** to watch one, or change them in `DT_BoaTesters`. `Tests/playtest` runs thousands of their fights without Unreal and prints who wins and what kills them. They are good for comparing one change with another. They cannot tell you whether the game is fun.

### The ash look
Everything is hand-pressed ash. The game rounds and roughens each model as it loads, dusts it with ash and runs cracks through it. Wounds make fire show through the cracks. Change it with the Clay, Ash and Crack rows in `DT_Look`. The cracks need the `M_Ash` material, which the setup step makes.

The numbers are in `Plugins/BellOfAshEvolution/Data`. The slice uses the `DT_Boa...` tables, plus `DT_Look` and `DT_Palette` for the graphics.

## The older evolution test
Nameless with Stillness, Wind and Fire (Game Bible, section 6B) is still here. Set a level's GameMode to `EvoGameMode` to play it.

### Change the numbers
All balance numbers are in `Plugins/BellOfAshEvolution/Data`, one CSV per Data Table. Save a CSV and press **L** while playing to reload.

To edit them inside Unreal instead, import a CSV into the plugin's Content folder, choose the matching `Evo...Row` type, and keep the `DT_` name. The asset is then used in place of the CSV.

| Table | Holds |
|---|---|
| DT_Class | Nameless's stats and rank caps |
| DT_Principles | How each principle is raised, and its technique |
| DT_PrincipleRanks | XP needed and passive bonuses per rank |
| DT_Techniques | Held Breath, Gone, Kindle |
| DT_Attacks | Timing, reach and damage, player and enemy |
| DT_Enemies | The Hollow |
| DT_Tuning | Movement, roll, parry, guard, hit feel, camera, arena |
| DT_Messages | On-screen text |
| DT_Look, DT_Palette | Light, fog, aura and colors |

The shapes and synthesized sounds are in code.

### What to judge
1. Play each style from rank 0. Does it feel different by rank 2?
2. Use 7, 8 and 9 to jump ranks. Is each technique worth waiting for?
3. Is any principle always the right choice, or never?
4. Do ranks come too fast or too slowly?

### Reuse the ranks
Copy `Plugins/BellOfAshEvolution`. `UResonanceComponent` is the part to keep: add it to your character and call `ReportEvent` from your own combat. The arena, pawn and enemy are only for this test.

`Tests/rules_test.cpp` plays the rules without Unreal, using the same tables.

`Tests/boa_parity` plays the real 17.3 browser game and checks that the C++ fight matches it. It needs a copy of that game, which is not in this repository.
