#!/bin/bash
# Makes Play.html, the browser version. Everything is inside that one file, so it opens with a double click.
# Needs clang and lld 18 with wasi-libc and libc++-18-dev-wasm32 libclang-rt-18-dev-wasm32 (apt), python3 with fonttools and brotli, and node.
# Usage: build.sh <work folder>
# With AUDIO=<folder with both unpacked audio packs> the recordings go inside too, and the page is written to <work folder>/Bell-of-Ash.html
# instead: the recordings are not for the public repository.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."; P="$ROOT/Plugins/BellOfAshEvolution"; S="$P/Source/BellOfAshEvolution"
[ -n "$1" ] || { sed -n 2,6p "$0"; exit 1; }
mkdir -p "$1/fonts"; cd "$1"; cp "$ROOT"/Tools/Reveal/{film.cpp,shim.h} "$HERE"/{play.cpp,page.js,index.html,sound.js,body.js,world.js} .
python3 "$ROOT/Tools/Reveal/cut.py" "$S"
python3 - "$P/Data" "$HERE/voices.csv" <<'P'
import glob,os,sys,csv,json
o='#pragma once\n#include <string>\ninline std::string BoaTables(const std::string& P)\n{\n'
for f in sorted(glob.glob(sys.argv[1]+'/DT_*.csv')):
	n=os.path.basename(f)
	if not(n.startswith('DT_Boa')or n in('DT_Look.csv','DT_Palette.csv')):continue
	o+='\tif (P == "/%s") { return R"CSV(%s)CSV"; }\n'%(n,open(f,encoding='utf-8-sig').read())
open('tables.h','w').write(o+'\treturn "";\n}\n')
T=lambda f:list(csv.DictReader(open(f,encoding='utf-8-sig')))
json.dump({'Voices':T(sys.argv[2])}|{k:T(f'{sys.argv[1]}/DT_Boa{k}.csv')for k in('Classes','Bosses','Builds','Difficulty','Places','Dodges','Powers','Fusions','Testers','Spells','Gaits','Auras','Arts','Weapons','Foes','Map','Text','Sounds')},open('data.json','w'))
P
C="clang++ --target=wasm32-wasi -stdlib=libc++ -std=c++20 -O3 -fno-exceptions -w -I . -I $ROOT/Tests/boa_parity -I $S/Public"
Jobs=(); for F in play.cpp "$S"/Private/{EvoScene,EvoMotion,BoaRules,BoaTesters}.cpp; do $C -c "$F" -o "$(basename "$F" .cpp).o" & Jobs+=($!); done
for J in "${Jobs[@]}"; do wait "$J"; done
$C -mexec-model=reactor {play,EvoScene,EvoMotion,BoaRules,BoaTesters}.o -Wl,--gc-sections,--strip-all,-z,stack-size=1048576 -o game.wasm
[ -d node_modules/three ] || npm install --silent --no-audit --no-fund three@0.170 esbuild@0.28
for F in imfellenglishsc/IMFeENsc28P.ttf imfellenglish/IMFeENit28P.ttf alegreyasans/AlegreyaSans-Medium.ttf alegreyasans/AlegreyaSans-Bold.ttf; do
	T="fonts/$(basename "$F" .ttf)"; [ -f "$T.ttf" ] || curl -fsSL -o "$T.ttf" "https://raw.githubusercontent.com/google/fonts/main/ofl/$F"
	[ -f "$T.woff2" ] || python3 -m fontTools.subset "$T.ttf" --unicodes=U+20-7E,U+A0-FF,U+2013-2026 --flavor=woff2 --output-file="$T.woff2"
done
python3 "$HERE/bodies.py" pack "$ROOT/Art/Models" bodies.json; python3 "$HERE/world.py" "$ROOT/Art" world.json; echo '{}' > bank.json; PAGE="${OUT:-$ROOT/Play.html}"
if [ -n "$AUDIO" ]; then python3 "$HERE/bank.py" "$P/Data" "$AUDIO" "$PWD/mp3" bank.json; PAGE="$PWD/Bell-of-Ash.html"; fi
node_modules/.bin/esbuild page.js --bundle --minify --format=iife --outfile=b.js --log-level=error
python3 - "$PAGE" <<'P'
import base64,sys
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
t=open('index.html').read()
for k in('IMFeENsc28P','IMFeENit28P','AlegreyaSans-Medium','AlegreyaSans-Bold'):t=t.replace('{{%s}}'%k,b(f'fonts/{k}.woff2'))
js=open('b.js').read().replace('</script','<\\/script')
t=t.replace('{{DATA}}',open('data.json').read().replace('<','\\u003c')).replace('{{WASM}}',b('game.wasm')).replace('{{BODIES}}',open('bodies.json').read()).replace('{{WORLD}}',open('world.json').read()).replace('{{BANK}}',open('bank.json').read()).replace('{{PAGE}}',js)
open(sys.argv[1],'w').write(t);print('Made',sys.argv[1].split('/')[-1]+',',len(t)//1024,'KB')
P
