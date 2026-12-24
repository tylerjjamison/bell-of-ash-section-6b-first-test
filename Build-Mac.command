#!/bin/bash
# Builds Bell of Ash, tests it, and opens it in Unreal.
# To run it: type "bash " in Terminal, drag this file in, and press Return.
# To put it in your own project: type a space after that, drag your .uproject in too, then press Return.
#   Your project is backed up first. The plugin is added to it, and no other file of yours is changed.
# To use a specific engine:  UE_ROOT="/path/to/UE_5.9" bash Build-Mac.command
HERE="$(cd "$(dirname "$0")" && pwd)" || exit 1
NAME=BellOfAshEvolution
PROJECT="$HERE/BellOfAshEvolutionTest.uproject"
if [ -n "$1" ]; then
	case "$1" in *.uproject) ;; *) echo "That is not a .uproject file: $1"; exit 1;; esac
	[ -f "$1" ] || { echo "Could not find $1"; exit 1; }
	PROJECT="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
fi
ROOT="$(dirname "$PROJECT")"
LOGS="$ROOT/Saved/Logs"

if ! xcodebuild -version >/dev/null 2>&1; then
	echo "Xcode is not ready. Install it from the App Store, open it once, and accept the license."
	echo "If it is installed, run:  sudo xcode-select -s /Applications/Xcode.app"
	exit 1
fi
if pgrep -x UnrealEditor >/dev/null 2>&1; then
	echo "Unreal is open. Save your work, close it, and run this again."
	exit 1
fi
if [ -z "$UE_ROOT" ]; then
	# The project's own version if it is installed, otherwise the newest Unreal 5
	FOLDER="${UE_SEARCH:-/Users/Shared/Epic Games}"
	WANT=$(sed -n 's/.*"EngineAssociation": *"\(5\.[0-9]*\)".*/\1/p' "$PROJECT")
	UE_ROOT="$FOLDER/UE_$WANT"
	[ -d "$UE_ROOT" ] || UE_ROOT=$(ls -d "$FOLDER"/UE_5.* 2>/dev/null | sort -t. -k2 -n | tail -1)
fi
if [ ! -f "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" ]; then
	echo "Could not find Unreal Engine 5. Run this again with its folder, for example:"
	echo "  UE_ROOT=\"/Users/Shared/Epic Games/UE_5.9\" bash Build-Mac.command"
	exit 1
fi

if [ "$ROOT" != "$HERE" ]; then
	BACKUP="$ROOT-backup-$(date +%Y%m%d-%H%M%S)"
	echo "Backing up to: $BACKUP"
	# Leaves out only what Unreal makes again by itself
	if ! rsync -a --exclude /Intermediate --exclude /DerivedDataCache --exclude /Binaries --exclude /Saved/Logs --exclude /Saved/Crashes "$ROOT/" "$BACKUP/"; then
		echo "The backup failed, so nothing was changed."
		exit 1
	fi
	OLD="$ROOT/Plugins/$NAME"
	mkdir -p "$ROOT/Plugins"
	if [ -e "$OLD" ]; then
		# Already backed up. Keep any assets made inside it, and point out table changes.
		if ! diff -rq "$OLD/Data" "$HERE/Plugins/$NAME/Data" >/dev/null 2>&1; then echo "The number tables differ from the new ones. Your old ones are in the backup, under Plugins/$NAME/Data."; fi
		rsync -a --delete --exclude /Content --exclude /Binaries --exclude /Intermediate "$HERE/Plugins/$NAME/" "$OLD/" || exit 1
	else
		rsync -a --exclude /Binaries --exclude /Intermediate "$HERE/Plugins/$NAME" "$ROOT/Plugins/" || exit 1
	fi
fi
mkdir -p "$LOGS"

fail() # what failed, log
{
	echo
	echo "$1. Copy everything from here down and paste it to Claude:"
	echo "----------------------------------------"
	xcodebuild -version | tr '\n' ' '; echo "| $(basename "$UE_ROOT")"
	if grep -qiE 'error|assert|fatal' "$2" 2>/dev/null; then grep -iE 'error|assert|fatal' "$2" | sort -u | head -30; else tail -30 "$2"; fi
	echo "----------------------------------------"
	echo "Full log: $2"
	exit 1
}

# Runs a command with a time limit, because macOS has no "timeout"
limited() # seconds, command...
{
	local LEFT=$1; shift
	"$@" >/dev/null 2>&1 &
	local JOB=$!
	while kill -0 $JOB 2>/dev/null; do
		if [ "$LEFT" -le 0 ]; then kill $JOB 2>/dev/null; sleep 5; kill -9 $JOB 2>/dev/null; return 1; fi
		sleep 1; LEFT=$((LEFT - 1))
	done
	wait $JOB
}

xcodebuild -version | tr '\n' ' '; echo
echo "Unreal: $UE_ROOT"
echo "Project: $PROJECT"

# A project without C++ of its own is built through Unreal's own editor target
TARGET=UnrealEditor
[ -f "$ROOT/Source/$(basename "$PROJECT" .uproject)Editor.Target.cs" ] && TARGET="$(basename "$PROJECT" .uproject)Editor"
echo "1/4 Building. The first time can take several minutes."
bash "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" "$TARGET" Mac Development -Project="$PROJECT" -WaitMutex >"$LOGS/Boa-Build.txt" 2>&1 || fail "BUILD FAILED" "$LOGS/Boa-Build.txt"

EDITOR_APP="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app"
EDITOR="$EDITOR_APP/Contents/MacOS/UnrealEditor"
COMMON=(-unattended -nosplash -nopause)

echo "2/4 Testing the rules inside Unreal. The first start prepares shaders and can be slow."
rm -f "$LOGS/Boa-Test.txt"
limited "${BOA_LIMIT:-1800}" "$EDITOR" "$PROJECT" "${COMMON[@]}" -nullrhi -nosound "-ExecCmds=Automation RunTests BellOfAsh; Quit" "-abslog=$LOGS/Boa-Test.txt"
grep -qE 'Result=\{?(Success|Passed)' "$LOGS/Boa-Test.txt" 2>/dev/null && ! grep -qE 'Result=\{?Fail' "$LOGS/Boa-Test.txt" || fail "THE TEST FAILED" "$LOGS/Boa-Test.txt"

echo "3/4 Making the Blueprints and the level, if they are not there yet."
rm -f "$LOGS/Boa-Setup.txt"
limited "${BOA_LIMIT:-1800}" "$EDITOR" "$PROJECT" "${COMMON[@]}" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities "-ExecutePythonScript=$ROOT/Plugins/$NAME/Scripts/boa_setup.py" "-abslog=$LOGS/Boa-Setup.txt"
grep -q "BELL OF ASH SETUP: DONE" "$LOGS/Boa-Setup.txt" 2>/dev/null || fail "SETUP FAILED" "$LOGS/Boa-Setup.txt"

echo "4/4 Playing by itself for 70 seconds. A game window opens and closes again."
rm -f "$LOGS/Boa-Play.txt"
limited "${BOA_LIMIT:-900}" "$EDITOR" "$PROJECT" /Game/BellOfAsh/L_BellOfAsh -game -windowed -ResX=1280 -ResY=720 -nosplash -BoaAutoplay "-abslog=$LOGS/Boa-Play.txt"
grep -q "BELL OF ASH AUTOPLAY OK" "$LOGS/Boa-Play.txt" 2>/dev/null || fail "THE PLAY TEST FAILED" "$LOGS/Boa-Play.txt"
grep -o "BELL OF ASH AUTOPLAY OK.*" "$LOGS/Boa-Play.txt" | head -1

echo
echo "ALL FOUR STEPS PASSED. Pictures of the test fight are in: $ROOT/Saved/Screenshots"
echo "Opening Unreal. Press Play, or use the arrow beside it for a separate window."
open -a "$EDITOR_APP" --args "$PROJECT" /Game/BellOfAsh/L_BellOfAsh
