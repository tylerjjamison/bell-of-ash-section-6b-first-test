#!/bin/bash
# Makes a reel of the real game with three different openings. Usage: make.sh <work folder> <reel name>
# Needs node with playwright, ffmpeg, and python3 with numpy, pillow, soundfile and kokoro-onnx (pip).
set -e
[ -n "$2" ] || { sed -n 2,3p "$0"; exit 1; }
HERE="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$1/fonts"; W="$(cd "$1" && pwd)"; J="$HERE/reels/$2.json"; [ -f "$J" ] || { echo "No such reel: $J"; exit 1; }
get() { [ -f "$W/$1" ] || { curl -fsSL -o "$W/$1.part" "$2" && mv "$W/$1.part" "$W/$1"; }; }
for F in imfellenglishsc/IMFeENsc28P imfellenglish/IMFeENit28P; do get "fonts/${F#*/}.ttf" "https://raw.githubusercontent.com/google/fonts/main/ofl/$F.ttf"; done
K=https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0
get kokoro.onnx $K/kokoro-v1.0.int8.onnx; get voices.bin $K/voices-v1.0.bin
export NODE_PATH="${NODE_PATH:-$(npm root -g)}"
echo "1/3 Voice"; python3 "$HERE/voice.py" "$J" "$W"
echo "2/3 Filming. This is the slow part without a graphics card"; P=(); for I in 0 1 2; do node "$HERE/shoot.js" "$J" "$W" $I 3 & P+=($!); done; for I in "${P[@]}"; do wait "$I"; done
echo "3/3 Cutting"; for I in 0 1 2; do python3 "$HERE/edit.py" "$J" "$W" $I; done
