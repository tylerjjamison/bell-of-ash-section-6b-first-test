---
name: bell-reels
description: Use when the user wants an Instagram reel, a posting plan or a look at reel numbers for Bell of Ash. Writes the script with three openings, speaks it, films it in the real game, plans the post and learns from the results.
---

# Bell of Ash reels

Five jobs, in order. Do the ones the user asked for.

## 1. Script
Copy a file in `Tools/Reels/reels/` and change it. 15 to 30 seconds. Something at risk, one question, a turn nobody expects, and a last line that asks for the next one.
- Write **three openings of different kinds**: a plain statement, a tease, a question. `*Stars*` mark the word that glows.
- Lore comes from `DT_BoaClasses.csv` or from the user. Never make it up. Leave out the Shrimp's telepathy: it is a story moment.
- Only show what is in the game today.
- First run `python3 Tools/Reels/rank.py` and lean towards what worked.

A shot: `id`, `hero` (row of `DT_BoaClasses.csv` from 0), `place` (0 cathedral, 1 drowned, 2 bones, 3 frozen, 4 wilds, 5 crimson town), `n` frames at 30 a second, `say`, `cam`. `cam` holds angle `a` from the front in degrees, distance `d`, camera height `z`, height looked at `h`; `[from, to]` moves it. `chase` looks past the fighter at the boss. `put` places the fighter, `keys` presses buttons at a frame, `hide` leaves out the boss, `hit` `thud` `tick` `drums` are sounds on the cut. A shot already filmed is kept, so **give a changed shot a new `id`**.

## 2 and 3. Voice and frames
`bash Tools/Reels/make.sh <work folder> <reel>` in the background: filming takes a while without a graphics card. Look at small drafts first: `SIZE=360x640 STEP=20 node Tools/Reels/shoot.js <reel.json> <draft folder>`. Then watch frames of the finished video before calling it done. `VOICE=am_onyx` or another Kokoro voice changes the narrator. The user's own recorded voice, saved as `say/<reel>_<shot id>.wav`, is better still.

## 4. Posting
Give the user the video, the caption and a time. Post it yourself only through a connector the user has connected, only their own account, and only after they said yes to that exact post. Never ask for their password. Add one row to `Tools/Reels/posts.csv` for each post.

## 5. Learning
Two days after a post, get its numbers from the user (a screenshot of "View insights" is enough) or a connector, fill in `posts.csv`, and run `python3 Tools/Reels/rank.py`. Say so when there are too few views to know.

## Rules
Videos and recordings stay out of the public repository. If somebody asks whether AI helped, the answer is yes.
