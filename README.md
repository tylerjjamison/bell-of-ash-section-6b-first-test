# Bell of Ash: evolution test 1

Nameless with Stillness, Wind and Fire, up to rank 3 (Game Bible, section 6B).

## Run it
1. Clone or download this repository to a short path on the computer that has Unreal Engine 5. You need a C++ compiler: Visual Studio with the "Game development with C++" workload on Windows, or Xcode on a Mac.
2. Double-click `BellOfAshEvolutionTest.uproject`. If your engine is not 5.7, right-click it, choose **Switch Unreal Engine version**, and pick yours.
3. Say **Yes** when it offers to rebuild missing modules.
4. Press **Play**. The arena builds itself. Keys are listed on screen; H hides them.

If the rebuild fails, send Claude the errors from `Saved/Logs`, or the first red lines from Visual Studio or Xcode.

### On a Mac
Install Xcode and open it once. Then open Terminal, type `bash ` with a space after it, drag `Build-Mac.command` into the window and press Return. It builds the test and opens Unreal, or prints the errors to paste to Claude.

Guard with **G** rather than Ctrl, because macOS treats Ctrl + click as a right click.

## Change the numbers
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

Only the stand-in look (shapes, colors, spark motion, synthesized sounds) is in code.

## What to judge
1. Play each style from rank 0. Does it feel different by rank 2?
2. Use 7, 8 and 9 to jump ranks. Is each technique worth waiting for?
3. Is any principle always the right choice, or never?
4. Do ranks come too fast or too slowly?

## Move it into the real project
Copy `Plugins/BellOfAshEvolution`. `UResonanceComponent` is the part to keep: add it to your character and call `ReportEvent` from your own combat. The arena, pawn and enemy are only for this test.

`Tests/rules_test.cpp` plays the rules without Unreal, using the same tables.
