# Bell of Ash in Unreal: version 42

**Newest work: see [HANDOFF.md](HANDOFF.md).** The text below describes the version before the route.

The first slice of the native port of version 17.3: **The Unbroken, the Zenks Pirate, the Religious Shrimp or the Curseborn against Ossric, the Bellwarden, Vesna, the Lamplighter, or Corvane, the Ossuary Saint**. It has stamina, dodge, parry, lock-on, spells of each fighter's own, evolutions and fused forms, a quick shot, flasks and Ossric's three phases, with his version 18 habits. The browser and Godot versions are separate and are not touched.

**Bosses:** you start against Ossric. Press **N** at the lantern for Vesna, again for Corvane, and again for the Glutted Oracle.

**Status:** with the new dodging and difficulty switched off, the fight rules match the browser game frame for frame, every spell and evolution included. The Unreal side has not yet been compiled or played on a Mac.

## Play it in a browser
Open `Play.html` on a computer. No Unreal and no internet needed. It runs this game's own fight, animation, effects and camera code, with all twenty-one fighters, all the bosses and six worlds to fight in, by keyboard and mouse, controller or touch. Pick a fighter, then a boss. To put it on itch.io, rename it to `index.html`, zip it and upload the zip as an HTML game. `bash Tools/Web/build.sh <work folder>` makes it again after a change to the code or the tables. The lighting and sound are the browser's own, so Unreal will look different.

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
| Attack, strong attack | Left click or J, right click or K | RB, RT |
| Guard, parry if timed | Shift | LB |
| Dodge, hold to sprint | Space | B |
| Lock on | Q or middle click | Click right stick |
| Cast a spell | 1, 2, 3: your own, then any you evolve | |
| Cast the last spell again | X | X |
| Cast the next spell, choose the next spell | C or V, T | LT, D-pad left |
| Shoot | R | Click left stick |
| Flask | F | Y |
| Rest at the lantern | E | A |
| At the lantern: class, build, evolve, boss | C, V, T, N | D-pad up, down, left, right |
| Watch a playtester | P | |

### Touch screens
Touch the screen and the buttons appear. Using a keyboard or controller hides them again.
- **Left thumb:** put it down anywhere on the lower left to move.
- **Right side:** Attack, Strong, Guard (tap just in time to parry, hold to block), Roll (hold to sprint), Magic, Shoot, Flask and Lock. Switch chooses the next spell. In the browser, tap a round icon to cast that spell.
- **Drag anywhere else** to turn the camera.
- **At the lantern:** Rest, Class, Build, Evolve, Boss and Watch. On the evolution ring, tap a power, then Take.

`Tests/touch_test.cpp` checks the buttons without Unreal.

A gold edge on the floor can be parried. Roll through a red one. A white ring means do not attack.

## Put it on a phone
1. Get it working on your computer first, with the steps above.
2. In Unreal, open **Platforms**. For an iPhone or iPad you need a Mac, Xcode and an Apple ID. For Android, install Android Studio with the versions Unreal 5.9 asks for.
3. Plug the phone in, choose it under **Platforms > Quick Launch**, and wait. The first time is slow.
4. To make a file to share, use **Platforms > Android** or **iOS > Package Project**.

To play your own `L_BellOfAsh` level instead of the plain one, set it as **Game Default Map** in Project Settings > Maps & Modes. The app's ID is `com.velocitydemon.bellofash`; change it in Project Settings before a store release if you want another. In your own project, also add `/Game/BellOfAsh` and `/Engine/BasicShapes` to **Additional Asset Directories to Cook**, and lock the screen to landscape.

This has not been tried on a phone yet, so speed and button size still need checking there.

## Make it yours
The setup step puts these in `/Game/BellOfAsh`, and never replaces one that already exists:
- **BP_BoaPawn**: difficulty, your own hero and boss looks, and *On Combat Moment*, which fires on hits, parries, phases and more.
- **BP_HeroLook, BP_OssricLook, BP_VesnaLook, BP_CorvaneLook, BP_OracleLook**: empty Blueprints for your own models. Choose them in BP_BoaPawn when they are ready.
- **BP_BoaGameMode** and **L_BellOfAsh**: the rules and level to play. Turn off *Build Arena* in BP_BoaPawn to use a level of your own.

### Bosses
- **Ossric, the Bellwarden**: huge and slow, with a bell on a chain. Roll through the rings it makes.
- **Vesna, the Lamplighter**: fast, with a rapier and a lamp. When she raises her blade inside a white ring, wait: hit it and she answers, leave it and she drops her guard. She throws lamps that leave fire, and vanishes to step out behind you. In her last phase she puts out the light, then has to stop to light it again. That is your chance. She leaves Fire behind.
- **Corvane, the Ossuary Saint**: a starved giant with a scythe for a crozier. Watch the floor, not him: red circles show where bone will rise. He throws the scythe, which comes back and can be parried both ways, and sends out grave lights that you can cut down for focus. In his last phase he sinks under the floor and comes up beneath you three times. Step off the circle, then hit him while he recovers. His grasp heals him. He leaves Cold behind.
- **The Glutted Oracle**: a giant in spiked plate, in the drowned kitchens under the castle. He breathes in and eats the last attack you used, which then does half damage until he serves it back to you. Switch attacks while he breathes in to choose what he eats, or hit his belly three times to make him give it up. In his last phase he serves everything you have used, until he chokes.

Each boss is a row of `DT_BoaBosses`, with its own strikes in `DT_BoaStrikes` and `DT_BoaStrings`. *Tuning* lists the numbers of `DT_BoaTuning` that differ for that boss. `Tests/vesna_test.cpp`, `Tests/corvane_test.cpp` and `Tests/oracle_test.cpp` check their tricks without Unreal, and `BOA_BOSS=Vesna` or `BOA_BOSS=Corvane` sends the playtesters at them.

### Classes and builds
- **The Unbroken** (Stillness): greatsword, a wider parry window, and Held Breath, which slows the world. Also has One Cut.
- **Zenks Pirate** (Wind): a fast rapier that is deadly from behind or after a parry, quicker feet, cheaper rolls, and one spell, Gale Step, an untouchable dash that cuts.
- **Religious Shrimp** (Water): a long crozier that breaks posture, more focus than anyone, flasks that heal more, and Tidewell, a pool that heals you and drags on foes. Also has Rime Ring and Sunshot. Free from the start, like the other two.
- **The Curseborn** (Anger): a hooded fighter with a ruby signet ring and a rope dart. Long, quick swings, a side kick to end the combo and a spinning kick for the heavy, but little health to hide behind. Red Toll spends health on a shockwave. Also has Cinder Wake. Every movement comes from a filmed performance. Leave them standing for eight seconds and they go through the whole routine.

A build adds 10 points to a class. Strength raises weapon damage. Intelligence raises magic damage, and each point above 10 also adds focus, a longer Held Breath and stronger blows while it is held. **Fresh** adds nothing. The numbers are in `DT_BoaClasses`, `DT_BoaWeapons` and `DT_BoaBuilds`.

### Difficulty
**Easy**, **Normal**, **Hard** and **Brutal** are rows of `DT_BoaDifficulty`. Easy and Normal were made kinder: blows hurt less, warnings last longer (*Warn*) and bosses use their nastiest tricks less often (*Tricks*). On both, each fall makes the next try hurt a little less, up to five times. Playtesters beat a boss on the first try nearly always on Easy and Normal, and about 70% of the time on Hard. They react better than most people, so use them to compare, not to predict.

### Spells and evolutions
Each spell belongs to one fighter, and fighters do not have the same number of them: the *Spells* column of `DT_BoaClasses`, strongest first. Evolving can teach a fighter another power. Focus comes back slowly by itself, and faster when you land blows. `Tests/spells_test.cpp` checks this without Unreal.

Every power is a spell and an always-on gift. Press **T** at the lantern to open the ring. The first evolution picks a second power, or your own again. The next two deepen one of the pair. Powers far from your own on the ring are weaker, and a vow gives full strength for one flask. The pair also fuses into one spell with its own name, such as Zenks's Blizzard.

This test starts with all three evolutions, so every spell can be tried. Set *Starting Evolutions* to 0 in BP_BoaPawn to earn them by beating bosses. Names and colors are in `DT_BoaPowers` and `DT_BoaFusions`, numbers in `DT_BoaTuning`.

### Dodging
A dodge starts the moment you press, protects you from its first frame, and gets you out of your own swing, a stagger or a drink. With no direction held you go backwards. Dodging through a blow gives back its stamina and some focus, and makes your next blow stronger. Dodging at nothing still tires you.

Every fighter has their own dodge ahead, to the side and back:

| | Ahead | Side | Back |
|---|---|---|---|
| The Unbroken | Shoulder roll | Barrel roll | Guarded step |
| Zenks Pirate | Deck slide | Cartwheel | Back handspring |
| Religious Shrimp | Bow and glide | Eddy | Tail snap |
| The Curseborn | Dive roll | Aerial | Back tuck |

Speed, length, safe time and cost are in `DT_BoaDodges`. The movements are in `EvoMotion.cpp`. `Tests/dodge_test.cpp` checks both without Unreal. To get 17.3's dodging back, copy the values in `Tests/boa_parity/original_17_3.csv` into `DT_BoaTuning`.

### The flood
When Ossric reaches his third phase he kneels, and blood and ash close in from the walls. The only dry place is inside him: run into him, no button needed, and you crawl into the bell. Attack in there to strike its heart. When the flood drains he is spent, and open to you. The `Flood` rows of `DT_BoaTuning` hold every time and number, and `FloodTime` 0 turns it off.

### Flasks
One flask lies hidden by the wall in each room, under a thread of gold light. Walk over it to carry one more, up to three. Each boss you beat makes every flask heal 20% more, up to three times. The `Flask` rows of `DT_BoaTuning` change this.

### What a blow sounds like
A blade sounds different on stone, wet floor, bone, bronze and cloth, and striking a wall throws sparks. `Walls` and `Floor` in `DT_BoaPlaces` and `Body` in `DT_BoaBosses` say what things are made of. `Metal` and `Tone` in `DT_BoaWeapons` say how a weapon rings.

### The rooms
Each boss has their own: the Bell Keep, the Drowned Cloister and the Ossuary. Glass, fog, stone and light colors, and which furnishings hang there, are in `DT_BoaPlaces`. The walls you can bump into have not moved.

### Playtesters
Seven simulated players fight with their own reflexes, nerve and habits, and learn from each death: The Newcomer, The Reckless, The Patient, The Duelist, The Caster, The Veteran and The Dancer, who only ever rolls. Press **P** to watch one, or change them in `DT_BoaTesters`. `Tests/playtest` runs thousands of their fights without Unreal and prints who wins and what kills them. They are good for comparing one change with another. They cannot tell you whether the game is fun.

### The ash look
Everything is hand-pressed ash. The game rounds and roughens each model as it loads, dusts it with ash and runs cracks through it. Wounds make fire show through the cracks. Change it with the Clay, Ash and Crack rows in `DT_Look`. The cracks need the `M_Ash` material, which the setup step makes.

The numbers are in `Plugins/BellOfAshEvolution/Data`. The slice uses the `DT_Boa...` tables, plus `DT_Look` and `DT_Palette` for the graphics.

### Turn a video into moves
`Tools/Motion/track.py` reads one person's movements out of a video, and `Tools/Motion/bake.py` turns them into `Private/EvoMotion.inl`, which the Curseborn plays back. Only the directions of the limbs are kept, never the picture. The moves are cut at the seconds listed in `CLIPS` in `bake.py`: change those, or film again, and bake. `EvoMotion.cpp` stretches each blow to the timing in `DT_BoaMoves`, plants the standing foot and swings the rope. `Tests/motion_test.cpp` checks it without Unreal.

### Make a gameplay reveal
`bash Tools/Reveal/make.sh <work folder>` films a trailer without Unreal. It runs the game's own fight rules, animation, effects and camera code with playtesters at the controls, then draws, scores and cuts it. The shots are listed in `Tools/Reveal/edit.py`. The lighting is close to the game's, not the same as Unreal's.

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
