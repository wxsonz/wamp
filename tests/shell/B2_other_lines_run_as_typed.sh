#!/bin/sh
# tests/shell/B2: the hook changes nothing but a song's path. shell B2.
set -- "$1" tmux ffmpeg bash
. "$(dirname "$0")/../lib/smoke.sh"
HOOK=$(realpath "$(dirname "$0")/../../shell/wamp.bash")
make_tracks
# a wamp that only says it was run: nothing may play here
printf '#!/bin/sh\n[ "$1" = audio ] && exec "%s" "$@"\necho RAN "$@"\n' \
	"$BIN" > "$TMP/bin/wamp"
chmod +x "$TMP/bin/wamp"
printf 'PS1="prompt> "\n. "%s"\n' "$HOOK" > "$TMP/rc"
start_terminal "bash --rcfile '$TMP/rc' -i"
run_in_terminal "cd '$LIB'"

# 1. commands, several words, a line over two rows
run_in_terminal 'echo one-$((1 + 1)); echo "t wo"'
wait_for "a plain command runs" on_screen "one-2"
on_screen "t wo" || fail "the second command did not run"
run_in_terminal 'for n in 5 6; do'
run_in_terminal 'echo "n$n"; done'
wait_for "a line over two rows runs" on_screen "n6"

# 2. a file that is not a song: bash's own answer
run_in_terminal './cover.png'
wait_for "a picture is not played" on_screen "cover.png: Permission denied"

# 3. a song among other words is an argument, not a command
run_in_terminal 'ls "1 - tone.flac" cover.png'
wait_for "ls still lists" on_screen_like "^'1 - tone.flac'  *cover.png$\|^1 - tone.flac"
run_in_terminal './1\ -\ tone.flac ./2\ -\ tone.flac'
wait_for "two songs on a line are left to bash" on_screen "Permission denied"

# 4. a line is never expanded to look at it: its $() runs once, when
#    bash runs the line (which then is no song's path: bash says so)
run_in_terminal '"$(echo boom >> ran-early)1 - tone.flac"'
wait_for "bash ran the line itself" on_screen "1 - tone.flac: command not found"
[ "$(cat "$LIB/ran-early")" = boom ] || fail "the \$() ran more than once"

# 5. Tab still completes commands
keys -l 'ech'
keys Tab
keys -l 'tab-ok'
keys Enter
wait_for "tab completes a command" on_screen_like "^tab-ok$"
on_screen "RAN" && fail "something was played"

# 6. and a song's path does reach the player (the stand-in says so),
#    also by an Enter typed ahead, which bash gets as a newline (C-j)
run_in_terminal './2\ -\ tone.flac'
wait_for "a song's path is played" on_screen 'RAN ./2 - tone.flac'
keys -l './1\ -\ tone.flac'
keys C-j
wait_for "a typed-ahead enter plays too" on_screen 'RAN ./1 - tone.flac'
echo "pass"
