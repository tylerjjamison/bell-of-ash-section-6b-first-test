#!/bin/bash
# Builds the test and opens it in Unreal. To run it: type "bash " in Terminal, drag this file in, press Return.
# To use a specific engine:  UE_ROOT="/path/to/UE_5.6" bash Build-Mac.command
cd "$(dirname "$0")" || exit 1
PROJECT="$PWD/BellOfAshEvolutionTest.uproject"
LOG="$PWD/Saved/Logs/Build-Mac.txt"
mkdir -p "$PWD/Saved/Logs"

if ! xcodebuild -version >/dev/null 2>&1; then
	echo "Xcode is not ready. Install it from the App Store, open it once, and accept the license."
	echo "If it is installed, run:  sudo xcode-select -s /Applications/Xcode.app"
	exit 1
fi
if [ -z "$UE_ROOT" ]; then
	# Newest Unreal 5 in the Epic Games Launcher's usual folder
	UE_ROOT=$(ls -d "${UE_SEARCH:-/Users/Shared/Epic Games}"/UE_5.* 2>/dev/null | sort -t. -k2 -n | tail -1)
fi
if [ ! -f "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" ]; then
	echo "Could not find Unreal Engine 5. Run this again with its folder, for example:"
	echo "  UE_ROOT=\"/Users/Shared/Epic Games/UE_5.6\" bash Build-Mac.command"
	exit 1
fi

xcodebuild -version | tr '\n' ' '; echo
echo "Unreal: $UE_ROOT"
echo "Building. The first time can take several minutes."
bash "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" BellOfAshEvolutionTestEditor Mac Development -Project="$PROJECT" -WaitMutex >"$LOG" 2>&1
RESULT=$?
if [ $RESULT -ne 0 ]; then
	echo
	echo "BUILD FAILED. Copy everything from here down and paste it to Claude:"
	echo "----------------------------------------"
	xcodebuild -version | tr '\n' ' '; echo "| $(basename "$UE_ROOT")"
	if grep -qiE 'error' "$LOG"; then grep -iE 'error' "$LOG" | sort -u | head -30; else tail -30 "$LOG"; fi
	echo "----------------------------------------"
	echo "Full log: $LOG"
	exit $RESULT
fi
echo "BUILD OK. Opening Unreal. Press Play when it has loaded."
open -a "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app" --args "$PROJECT"
