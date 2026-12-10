# tests/lib/smoke.sh: sourced by the scripts in tests/smoke and
# tests/cli. Sets up a world of its own (PROOF-9): temporary XDG
# folders, a private tmux server, an mpv that makes no sound, three
# short tracks. tests/lib/CONTRACT.md
#
#   set -- "$1" [tmux] [ffmpeg] [mpv]
#   . "$(dirname "$0")/../lib/smoke.sh"
#
# The words after the command are the programs the test can't run
# without: missing one, the test is skipped (exit 77). They are set as
# the script's own arguments because sh gives none to a sourced file.

BIN=$(realpath "$1")
shift
for program in "$@"; do
	if ! command -v "$program" >/dev/null 2>&1; then
		echo "skip: $program is not installed"
		exit 77
	fi
done

TMP=$(mktemp -d "${TMPDIR:-/tmp}/wtp.XXXXXX")
SERVER="wtp$$"
LIB="$TMP/music/Some Album"
SOCK="$TMP/run/wamp/mpv.sock"
mkdir -p "$TMP/run" "$TMP/state" "$TMP/home" "$TMP/bin" "$LIB"
chmod 700 "$TMP/run"
export XDG_RUNTIME_DIR="$TMP/run" XDG_STATE_HOME="$TMP/state"
export HOME="$TMP/home" TMUX_TMPDIR="$TMP"
unset TMUX SWAYSOCK WAMP_RECORD

# the real mpv, with its sound thrown away
REAL_MPV=$(command -v mpv)
if [ -n "$REAL_MPV" ]; then
	printf '#!/bin/sh\nexec %s --ao=null "$@"\n' "$REAL_MPV" \
		> "$TMP/bin/mpv"
	chmod +x "$TMP/bin/mpv"
fi
PATH="$TMP/bin:$PATH"

cleanup()
{
	tmux -L "$SERVER" kill-server 2>/dev/null
	pkill -f -- "--input-ipc-server=$SOCK" 2>/dev/null
	rm -rf "$TMP"
}
trap cleanup EXIT

fail()
{
	echo "FAIL: $*"
	echo "--- screen ---"
	screen 2>/dev/null
	exit 1
}

# three tracks of 40 s, named so natural order differs from byte order
make_tracks()
{
	for n in 2 10 1; do
		ffmpeg -v error -f lavfi -i "sine=frequency=$((200 + n * 40)):duration=40" \
			-metadata title="Tone $n" -metadata artist="The Sines" \
			-metadata album="Some Album" -metadata date=2026 \
			"$LIB/$n - tone.flac" || fail "ffmpeg could not make a track"
	done
	ffmpeg -v error -f lavfi -i "color=c=teal:s=64x64" -frames:v 1 \
		"$LIB/cover.png" || fail "ffmpeg could not make a cover"
}

# a 92x22 terminal with a shell in it (or the command given)
start_terminal()
{
	tmux -L "$SERVER" -f /dev/null new-session -d -x 92 -y 22 -s main \
		"${1:-env PS1='prompt> ' sh}" || fail "tmux did not start"
}

keys()
{
	tmux -L "$SERVER" send-keys -t main "$@"
}

# types a command line into the shell
run_in_terminal()
{
	keys -l "$*"
	keys Enter
}

screen()
{
	tmux -L "$SERVER" capture-pane -p -t main
}

# wait_for <what it is> <command...>: until the command succeeds; 8 s
wait_for()
{
	what=$1
	shift
	tries=0
	until "$@" >/dev/null 2>&1; do
		tries=$((tries + 1))
		[ "$tries" -gt 80 ] && fail "never happened: $what"
		sleep 0.1
	done
}

on_screen()
{
	screen | grep -qF -- "$1"
}

# the same, with a grep pattern
on_screen_like()
{
	screen | grep -q -- "$1"
}

status_has()
{
	"$BIN" ctl status --json 2>/dev/null | grep -qF -- "$1"
}

mpv_running()
{
	pgrep -f -- "--input-ipc-server=$SOCK" >/dev/null
}

mpv_gone()
{
	! mpv_running
}
