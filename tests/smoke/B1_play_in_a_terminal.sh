#!/bin/sh
# tests/smoke/B1: the real command in a real (private) terminal: one
# file brings its folder, keys reach mpv, quitting leaves nothing.
# cli B1 B2 B4, sys/term B1.
set -- "$1" tmux ffmpeg mpv
. "$(dirname "$0")/../lib/smoke.sh"
make_tracks
start_terminal

# 1. one file: its folder is the queue, in natural order, starting there
run_in_terminal "$BIN '$LIB/2 - tone.flac'"
wait_for "the chosen track shows" on_screen "Tone 2"
wait_for "the queue heading" on_screen "queue 2/3"
on_screen "▸ 2  2 - tone" || fail "the chosen track is not the one marked"
on_screen "3  10 - tone" || fail "10 does not sort after 2"
wait_for "status says playing" status_has '"state":"playing"'
status_has '"queue_index":1,"queue_count":3' || fail "wrong queue"

# 1b. the folder's cover takes the place of the placeholder (chafa is
#     optional: checked where it is installed)
cover_shown()
{
	! on_screen "♪"
}
if command -v chafa >/dev/null 2>&1; then
	wait_for "the cover is drawn" cover_shown
fi

# 2. keys reach mpv, and the screen follows
keys space
wait_for "space pauses" status_has '"state":"paused"'
# (mpv lands a relative seek on the audio frame before the target)
keys l
wait_for "l seeks on" on_screen_like "0:0[4-9]  "
keys -
wait_for "- turns it down" on_screen "45%"
keys n
wait_for "n plays the next" on_screen "Tone 10"
keys k
keys k
keys Enter
wait_for "enter plays the highlighted" on_screen_like "Tone 1$"
wait_for "the heading follows" on_screen "queue 1/3"
wait_for "enter also starts it" status_has '"state":"playing"'

# 3. ctl does the same from outside
"$BIN" ctl vol 20 || fail "ctl vol failed"
wait_for "ctl vol" status_has '"volume_pct":65'
"$BIN" ctl seekpct 50 || fail "ctl seekpct failed"
wait_for "ctl seekpct" on_screen_like "0:[12][0-9]  "
"$BIN" ctl status | grep -q "^playing	Tone 1	0:[12][0-9]/0:40	vol 65%$" \
	|| fail "status line: $("$BIN" ctl status)"

# 4. q: music off, terminal back, volume kept. (mpv is gone a moment
#    before the player has left the terminal, and keys typed in that
#    moment are read raw: sh never runs them. Its second prompt says
#    the player has left)
shell_is_back()
{
	[ "$(screen | grep -c '^prompt>')" = 2 ]
}
keys q
wait_for "mpv stops with the player" mpv_gone
wait_for "the shell's prompt is back" shell_is_back
run_in_terminal 'echo back-$((40 + 2))'
wait_for "the shell is back and echoes" on_screen "back-42"
[ "$(cat "$XDG_STATE_HOME/wamp/volume")" = 65 ] \
	|| fail "the volume was not saved"
"$BIN" ctl toggle 2>&1 | grep -q "no player is open" \
	|| fail "ctl found a player after quit"

# 5. the saved volume comes back
run_in_terminal "$BIN '$LIB'"
wait_for "a folder plays from its first track" on_screen "queue 1/3"
wait_for "the volume is the saved one" on_screen "65%"
keys q
wait_for "mpv stops again" mpv_gone
echo "pass"
