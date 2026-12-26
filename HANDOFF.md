# Handoff, 25 December 2026

Branch `claude/all-twenty` holds everything below. `main` is untouched and older.

## Update, 26 December 2026, night (latest): Unreal catches up, and a floating Shrimp
- **Unreal:** the journey, its people, resting, raising stats, saving, talking and weapon arts are now in the Unreal code (`BoaGameJourney.inl`), and the tables it needs are loaded. It passes a check against a stand-in for Unreal's headers, with clang's shadow warnings on. **It has not been compiled in the real engine.** Start with `MAC-START.md`. This replaces every older note below that says Unreal does not compile on this branch.
- **The Shrimp floats** a hand above the ground (`Hover` in `DT_BoaGaits.csv`), makes no footsteps, no longer rocks, and his staff reaches about 20% further (`DT_BoaMoves.csv`). Robot players on Hard, first try, against three bosses: 79% before, 82% after.
- `claude/open-world` holds the start of the connected world: six places, doors, bell sites, thirteen new enemies. It does not build yet.

## Update, 26 December 2026: builds, paths, weapon arts, proportions
- **Tiers** (`Tier` in `DT_BoaClasses.csv`) are rarity and a colored letter, never power. The Deprived is D and starts with 7 in every stat.
- **Seven stats:** Vigor, Endurance, Strength, Intelligence, Luck, Faith, Stillness. Old saves still open. Spells answer to Intelligence or Faith, whichever is stronger. Luck gives lucky blows and Essence. Faith strengthens flasks and makes parries heal. Stillness widens the parry and breaks stances sooner. Numbers are at the end of `DT_BoaTuning.csv`.
- **Weapon letters** S to E for Strength, Intelligence, Faith and Luck in `DT_BoaWeapons.csv`. `Boa::Grade` in `BoaRules.h` says what each letter is worth.
- **Three paths:** any of the eight powers can be taken at each of three evolutions. The road gives one at the first ember, one at the bell, one at the last ember. The first new power fuses with your own; a third brings its own spell.
- **Weapon arts are animated in Blender:** `Tools/Blender/arts.py` makes `Art/Blender/WeaponArts.blend` and bakes it into `EvoActs.inl`. Edit the .blend by hand, then run the script with `--from-blend`.
- **Limbs and heads:** `Art/Models/Proportions.csv`. The page build applies it.
- **Atmosphere:** `DT_BoaAuras.csv` gives each fighter their own drifting pieces and edge light.
- **Phones:** one magic button. Tap casts, hold shoots.
- Fixed: fighters with no spell of their own started with the weapon art on the magic button.
- Robot players, first try, average of four bosses on Hard: no build 70%, and 88 to 93% for each build with 10 points spent. By fighter 40% (Deprived) to 91%. No person has tested this balance.
- Unreal has the same rules, tables and animation code, but was **not compiled**, has no screen for raising stats, and does not use the Blender bodies or `Proportions.csv`.
- New check: `node Tests/web/run.js <full path to page> x Tests/web/builds.js`.

## Update, 26 December 2026, evening: scenes, story, voices
**New**
- Squirrel is the 21st fighter: Nutcracker, Acorn Volley, Borrowed Time. His stats and tier are not from the design document.
- The road has a contract quest with a betrayal (Oru), a hidden duel (the other squirrel, in a buried box) and a duel only the Shrimp can find (the dry well). Rules: `BoaRoute.inl`. Lines: `DT_BoaText.csv`, keys `Tale*`, `Elder*`, `Scene*`. All names and lines are placeholders the creator may change.
- Five short scenes: waking, the bell, the bridge, the Jailer's entrance, his fall. `Tools/Web/page.js`, under "Scenes".
- Voices and footsteps: `Tools/Web/voices.csv` says who has which throat and foot; `Tools/Web/sound.js` makes the sounds. The Shrimp has no voice on purpose.
- The camera stays inside walls on the road and steps back for the Jailer. The road is darker; the six worlds are lit closer to their pictures.

**Checked in this version**
- Rules tests: rules, spells, route, dodge, motion, corvane, vesna, oracle, flood, touch. Page tests: builds, road, tale (parts 1 and 2), fighters, bodies. Saves with 9, 12 and 13 numbers load.
- Playtesters, 24 people per personality, five bosses, first try: Normal 90 to 99% (Deprived 84), Hard 62 to 84% (Deprived 43, on purpose).

**Known gaps**
- The Unreal project on this branch has not been compiled: it needs the Mac (`bash Build-Mac.command`). The route, story, scenes and new voices exist only in the browser version.
- The six worlds are arenas in Practice, not regions you can walk through on the journey.
- Ossric, the Jailer and the five road enemies still have the older bodies. No real phone or Safari test yet.
- The voices were tuned by measurement, not by ear.

## Update, 26 December 2026: everything is on `claude/all-twenty`
- The Blender fighters and the Glutted Oracle fight, made on two other branches, are now merged here with the twenty fighters and the route.
- The Oracle (`Glutton` in the tables, because a playable `Oracle` already exists) fights in the Drowned Kitchens with his own music, entrance and roar. He wears the playable Oracle's Blender model, 1.8 times as large. He is only in practice mode, not on the road.
- Phones: tested in an emulated iPhone, Android and tablet with real touch events, upright and sideways. Drag to walk works and the hints no longer cover the buttons. **No real phone has been tried**, and Safari was not available here.
- Sound: a limiter at the end stops clipping (it used to peak at +1.1 dB, now -1.6 dB), and the music dips for parries, breaks, phases and deaths.
- Robot players beat the Oracle first try 96% of the time on Normal and 65% on Hard, close to the other bosses.
- Page size: 29 MB, or 41 MB with recordings.
- Still old bodies: Ossric, the Jailer and the five road enemies.
- Not rebuilt from version 17.3: enemies that belong to each region (hounds, archers, shield bearers, wights, shrikes) and Ilvane.

## Update, 26 December 2026: branch `claude/bold-franklin-5wb7k2`
This branch joins `claude/all-twenty` with the fighters made in Blender. Where the text below differs, this part is right.
- All 20 fighters in `Play.html` now wear their Blender models. Vesna and Corvane wear theirs as bosses too. The picture bodies in `Art/Bodies` are no longer used.
- `Tools/Web/body.js` reads the game's joints every frame and bends each model to match, so every attack, dodge, guard and hit works without new animations. `Tools/Web/bodies.py` makes the light copies in `Art/Models` (16,000 triangles each).
- Ossric, the Jailer and the five enemies still have their old shapes.
- `Cadence` in `DT_BoaGaits.csv` is 1 for nearly everyone. Other values make planted feet slide.
- The page is 28 MB. It draws at up to 1080 lines and lowers that by itself when it is slow. Speed on a real graphics card is still unmeasured.
- Check the bodies: `node Tests/web/run.js <full path to page> x Tests/web/bodies.js`.
- For itch.io: put `Play.html` in a zip under the name `index.html`.
- Unreal still does not compile on this branch. Use `main`.

**Playable now:** `Play.html` (open it in a desktop browser). It uses sounds made in code. A second version with the recorded audio is given to Tyler directly, because the audio packs say not to put recordings in a public repository.

**Not working yet:** the Unreal project on this branch does **not compile**. Use `main` for Unreal until the list under "Unreal" is done.

## Finished, in the browser version
- The route: Graves, West Graves, Bell Square, Bridge of Ash, last ember, the Forgotten Jailer, silver gate, ending. The boss climb is gone.
- Five enemies: Gravedigger, Unburied, Last Watch, Lantern-Bearer, Captain.
- Ringing the bell wakes the dead and opens the iron shortcut. Embers heal, bring enemies back and raise levels. Dying drops Essence where you fell.
- All 20 fighters. The five new ones must be found on the road before they can be chosen.
- 12 weapon arts: G, Shift + right click, or LB + RT.
- One saved journey per fighter. Each part of the road answers one question about the fighter and opens the next.
- The older boss fights, under Practice.

## The picture look (browser version)
- 15 fighters have bodies made from Tyler's line-up pictures by `Tools/Art/bodies.py`: cut out, given depth, hung on the game's joints. The pictures are flat, so the backs and cloaks are invented. Limbs the pictures hide are copied from the fighter's other side.
- Six worlds in the style of the world pictures (`Tools/Web/world.js`), with things and skies cut from them (`Tools/Art/props.py`, `skies.py`, `tiles.py`). Ossric, Vesna, Corvane and the Jailer wait in the first four. All six can be chosen under Practice.
- The road has the Rift sky, statues and bonfires. The menu shows the chosen fighter from the front.
- The Shrorwm: `Truth` and `Hails` in `DT_BoaClasses.csv`. `Hails` is what people call out when they see that fighter, `Truth` is told last.
- The raw pictures are not in this repository. What was made from them is in `Art/`.
- No picture exists for Fourswarm, Manishe, Asheladd, the Glass Cantor, Old Hundredweight, Ossric, the Jailer or the enemies. They have new materials on their old shapes.
- None of this is in Unreal yet.

## Test results
| Check | Result |
|---|---|
| Rules tests (route, spells, dodge, motion, touch, bosses) | All pass |
| Combat compared with version 17.3 | 0 differences |
| Road in the real page: shut gate, bell, gate opens, Jailer falls, ending | Pass. The script teleports between places and skips the Jailer to his last phase |
| Death, dropped Essence, ember menu, save and reload | Pass |
| All 20 fighters: footsteps, footstep layer, weapon sounds | Pass |
| Page crash (about 1 run in 3) | Fixed: 0 in 48 runs. The cause was a pointer kept to a moved model part |
| Stand-in Unreal compile | Pass (not the real engine) |

## Known bugs and gaps
- The page is about 15 MB (26 MB with recordings), and nobody has measured its speed on a real graphics card. It lowers its own quality when it is slow.
- Close up from the side, fighters look flatter than from the front. Some hands end bluntly.
- The worlds are round arenas with a painted distance, not places to walk through.
- The road is probably too easy: the test bot reached the last ember with 0 deaths on all four fighters tried. Tune `FoeDamage`, `FoeHealth` and `FoeTokens` in `DT_BoaTuning.csv`.
- The camera can go through walls and arches on the road. Seen at the entrance to Bell Square.
- Nobody has played the road or the Jailer from start to finish by hand yet.
- Phones and real controllers are untested with the new route.
- `main` still has the crash bug.
- The README describes the version before the route.

## Audio
Done in the browser: 197 recordings; music and ambience per area and boss; enemies, magic, impacts, menus. The elemental patch plays on real foot plants and swings, and elements come from the game's own data. Without recordings the code-made sounds play; the two are never mixed for the same moment.

Still to do:
- Listen to it. Levels were set by measurement only, nobody has judged the mix by ear.
- The Jailer has no music of his own in the bank. He borrows Ossric's violin track.
- Not used: Ilvane sounds, chest, weapon pickup. The Bell Maiden voice is a stand-in made by a computer.
- Everything in Unreal: importing the recordings and playing them.

## Unreal, in order
1. `BoaTables.h/.cpp`: load `DT_BoaFoes`, `DT_BoaMap`, `DT_BoaSounds`, `DT_BoaArts` and the `Art` and `Sound` columns. `Tests/boa_parity/load.h` and `FTables` in `Tools/Reveal/film.cpp` show how.
2. `PlayFile` and `PlaySong` (called from `BoaGameSound.inl`), and an import script into `/Game/BellOfAsh/AudioBankV1/`.
3. `BoaGame.cpp`: create the world and enemies, call `ShowFoes`, `ShowWorld` and `HearAll`, add the weapon art and use keys, Essence and enemy bars, the ember menu, saving.
4. Compile on the Mac in 5.9. None of the new code has been in the real engine.

## Commands
- Build the page: `Tools/Web/build.sh <work folder>`. With `AUDIO=<folder with both unpacked packs>` first, it writes `<work folder>/Bell-of-Ash.html` with recordings inside. **Do not commit that file.**
- Check the page (needs Playwright): `node Tests/web/run.js <full path to page> <picture prefix> Tests/web/road.js`, or `fighters.js` (needs the version with recordings).
- `Tests/web/memory.cpp`: build it natively with `-fsanitize=address` next to the generated files in the work folder.
- Map: `DT_BoaMap.csv`. Enemies: `DT_BoaFoes.csv`. Arts: `DT_BoaArts.csv`. Sounds: `DT_BoaSounds.csv`.
