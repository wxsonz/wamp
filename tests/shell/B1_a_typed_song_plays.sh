#!/bin/sh
# tests/shell/B1: in a real bash with the hook sourced, a song's path
# typed at the prompt plays, and Tab completes it. shell B1.
set -- "$1" tmux ffmpeg mpv bash
. "$(dirname "$0")/../lib/smoke.sh"
HOOK=$(realpath "$(dirname "$0")/../../shell/wamp.bash")
make_tracks
ln -s "$BIN" "$TMP/bin/wamp"
printf 'PS1="prompt> "\n. "%s"\n' "$HOOK" > "$TMP/rc"
start_terminal "bash --rcfile '$TMP/rc' -i"
run_in_terminal "cd '$LIB'"

# the shell has the terminal again: its prompt is the last line
prompt_back()
{
	[ "$(screen | grep -v '^$' | tail -n 1)" = "prompt>" ]
}

played()
{
	wait_for "$1 plays" on_screen "$2"
	keys q
	wait_for "mpv stops after $1" mpv_gone
	wait_for "the prompt is back after $1" prompt_back
}

# 1. ./ and Tab: the song completes, Enter plays it, its folder queued
keys -l './2'
keys Tab
wait_for "tab completes a song after ./" on_screen './2\ -\ tone.flac'
keys Enter
played "./song" "queue 2/3"
on_screen 'prompt> wamp ./2\ -\ tone.flac' \
	|| fail "the line shown is not the one that ran"

# 2. a bare name: no command starts with 10, so Tab offers the song
keys -l '10'
keys Tab
wait_for "tab completes a bare song name" on_screen '10\ -\ tone.flac'
keys Enter
played "a bare name" "queue 3/3"

# 3. in quotes, and from another folder by its full path
run_in_terminal "'1 - tone.flac'"
played "a quoted name" "queue 1/3"
run_in_terminal "cd /"
run_in_terminal "$(printf '%s' "$LIB/10 - tone.flac" | sed 's/ /\\ /g')"
played "a full path" "queue 3/3"
echo "pass"
