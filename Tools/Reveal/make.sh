#!/bin/bash
# Makes the gameplay reveal without Unreal. Needs g++, python3 with numpy, node with playwright, and ffmpeg.
# Usage: make.sh <work folder> [width x height] [draw every Nth frame, to preview]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."; P="$ROOT/Plugins/BellOfAshEvolution"; S="$P/Source/BellOfAshEvolution"
[ -n "$1" ] || { sed -n 2,3p "$0"; exit 1; }
mkdir -p "$1/s" "$1/fonts"; cd "$1"; RES=${2:-1920x1080}; STEP=${3:-1}; export BOA_DATA="$P/Data"
cp "$HERE"/*.js "$HERE"/*.py "$HERE"/*.cpp "$HERE"/*.h .
python3 - "$S" <<'P'
import sys
S=sys.argv[1]; g,h,v=(open(S+f).read() for f in('/Private/BoaGame.cpp','/Public/BoaGame.h','/Private/EvoVisuals.cpp'))
def cut(t,a,b): i=t.index(a); return t[i:t.index(b,i)]
def out(n,t): open(n,'w').write(t)
out('gen_look.h',cut(g,'namespace BoaLook','ABoaPawn::ABoaPawn()'))
out('gen_members.h',cut(h,'	struct FSpike','	UPROPERTY()\n	TObjectPtr<UCameraComponent>'))
out('gen_state.h',cut(h,'	FVector HeroAt =','	int32 AutoShots'))
out('gen_funcs.h',cut(h,'	void ShedAsh(','	void Restart(')+cut(h,'	bool IsGale()','};'))
out('gen_fx.h',cut(v,'void AEvoFighterVisual::Animate','void AEvoFighterVisual::SetBlade')+cut(v,'void AEvoFighterVisual::GetBlade','// ---------- Effects')+cut(v,'EvoScene::FPart& AEvoFx::Batch','void AEvoFx::Commit'))
out('gen_pawn.h',cut(g,'void ABoaPawn::ClearEffects()','// ---------- Evolving')+cut(g,'void ABoaPawn::Say(','// ---------- For Blueprints'))
P
g++ -std=c++20 -O2 -w -I . -I "$ROOT/Tests/boa_parity" -I "$S/Public" film.cpp "$S/Private/EvoScene.cpp" "$S/Private/EvoMotion.cpp" "$S/Private/BoaRules.cpp" "$S/Private/BoaTesters.cpp" -o film
[ -d node_modules/three ] || npm install --silent --no-audit --no-fund three@0.170 esbuild@0.28
for F in imfellenglishsc/IMFeENsc28P.ttf imfellenglish/IMFeENit28P.ttf alegreyasans/AlegreyaSans-Medium.ttf; do [ -f "fonts/${F#*/}" ] || curl -fsSL -o "fonts/${F#*/}" "https://raw.githubusercontent.com/google/fonts/main/ofl/$F"; done
node_modules/.bin/esbuild page.js --bundle --outfile=b.js --log-level=error
./film geo=geo; python3 edit.py; python3 audio.py
export NODE_PATH="${NODE_PATH:-$(npm root -g)}"
for I in 0 1 2 3; do node render.js "$RES" frames $I 4 "$STEP" & done; wait
[ "$STEP" = 1 ] || { echo "Preview frames are in $PWD/frames"; exit 0; }
python3 - "$RES" <<'P'
import json,os,subprocess,sys
W,H=sys.argv[1].split('x'); T=json.load(open('timeline.json'))['frames']
if not os.path.exists('black.jpg'): subprocess.run(['ffmpeg','-v','error','-f','lavfi','-i',f'color=black:s={W}x{H}','-frames:v','1','black.jpg'],check=True)
open('list.txt','w').write(''.join("file '%s'\nduration %.6f\n"%('frames/%05d.jpg'%i if f['s'] else 'black.jpg',1/30) for i,f in enumerate(T)))
P
ffmpeg -v error -y -f concat -safe 0 -i list.txt -i score.wav -r 30 -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p -af loudnorm=I=-14:TP=-1.2 -c:a aac -b:a 256k -ar 48000 -movflags +faststart -shortest reveal.mp4
echo "Made $PWD/reveal.mp4"
