#!/bin/sh
# tests/smoke/B3: however the player ends, its mpv ends too. cli B4.
set -- "$1" tmux ffmpeg mpv
. "$(dirname "$0")/../lib/smoke.sh"
make_tracks

# this test's player: the parent of the mpv on this test's socket
# (other tests run the same command at the same time)
find_player()
{
	ps -o ppid= -p "$(pgrep -f -- "--input-ipc-server=$SOCK")" | tr -d ' '
}

player_gone()
{
	! kill -0 "$player" 2>/dev/null
}

for how in TERM KILL quit; do
	# a terminal of its own each time: a tmux server that is still
	# shutting down can't be started again under the same name
	SERVER="wtp$$$how"
	start_terminal
	run_in_terminal "$BIN '$LIB/1 - tone.flac'"
	wait_for "the player is up ($how)" status_has '"state":"playing"'
	mpv_running || fail "no mpv to begin with"
	player=$(find_player)
	case $how in
		quit) "$BIN" ctl quit || fail "ctl quit failed" ;;
		*) kill "-$how" "$player" || fail "no player to kill" ;;
	esac
	wait_for "mpv gone after $how" mpv_gone
	wait_for "the player gone after $how" player_gone
	tmux -L "$SERVER" kill-server
done
echo "pass"
