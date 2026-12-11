#!/bin/sh
# tests/smoke/B2: `open` hands its files to the player that is open
# instead of making a window, and the mouse works. cli B2 B3,
# sys/de_sway B1.
set -- "$1" tmux ffmpeg mpv
. "$(dirname "$0")/../lib/smoke.sh"
make_tracks
start_terminal
mkdir "$TMP/music/Other"
cp "$LIB/1 - tone.flac" "$TMP/music/Other/solo.flac"
printf '#!/bin/sh\n' > "$TMP/bin/swaymsg"
chmod +x "$TMP/bin/swaymsg"

run_in_terminal "$BIN '$LIB/1 - tone.flac'"
wait_for "the player is up" on_screen "queue 1/3"

# 1. open: no window, the running player takes the file and is raised
RECORD="$TMP/record"
SWAYSOCK=fake WAMP_RECORD="$RECORD" "$BIN" open \
	"$TMP/music/Other/solo.flac" || fail "open failed"
wait_for "the open player took the file" status_has '/Other/solo.flac'
status_has '"queue_count":1' || fail "the old queue stayed"
want='swaymsg	-q	[app_id="^dev.wamp$"] move container to workspace current, focus'
[ "$(cat "$RECORD")" = "$want" ] \
	|| fail "open ran: $(cat "$RECORD")"
[ "$(pgrep -fc -- "--input-ipc-server=$SOCK")" = 1 ] \
	|| fail "not exactly one mpv"

# 2. a click in the middle of the bar (row 19, columns 9-84) seeks there
keys space
wait_for "paused" status_has '"state":"paused"'
keys -l "$(printf '\033[<0;46;19M\033[<0;46;19m')"
wait_for "the click seeks to the middle" on_screen_like "0:1[89]  "
# dragging to the far right, past the bar, goes to the end
keys -l "$(printf '\033[<0;46;19M\033[<32;90;19M\033[<0;90;19m')"
wait_for "the drag seeks to the end" on_screen_like "0:\(39\|40\)  "
# the back button (row 20) and the wheel
keys -l "$(printf '\033[<0;4;20M\033[<0;4;20m')"
wait_for "the back button starts the track over" on_screen "0:00  "
keys -l "$(printf '\033[<64;50;5M')"
wait_for "the wheel turns it up" on_screen "52%"

# 3. an mpv slow to answer (stopped for 0.6 s here) still gets every
#    line of an `open`: the file, and the play that ends the pause
mpv_pid=$(pgrep -f -- "--input-ipc-server=$SOCK")
kill -STOP "$mpv_pid"
(sleep 0.6; kill -CONT "$mpv_pid") &
"$BIN" open "$LIB/2 - tone.flac" || fail "open to a slow player failed"
wait_for "the slow player took the file" status_has '/2 - tone.flac'
wait_for "the slow player plays" status_has '"state":"playing"'

# 4. a second player, in another terminal, plays through the same mpv
tmux -L "$SERVER" new-window -d -t main "$BIN '$LIB/10 - tone.flac'"
wait_for "the second player's file plays" status_has '/10 - tone.flac'
[ "$(pgrep -fc -- "--input-ipc-server=$SOCK")" = 1 ] \
	|| fail "the second player started its own mpv"

# 5. closing the terminal ends the music
tmux -L "$SERVER" kill-session -t main
wait_for "closing the terminal stops mpv" mpv_gone
echo "pass"
