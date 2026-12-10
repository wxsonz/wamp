#!/bin/sh
# tests/cli/B2: every way to get it wrong ends in one line that says
# what, and the right exit code. cli B5 B6.
set -- "$1"
. "$(dirname "$0")/../lib/smoke.sh"
mkdir -p "$TMP/empty" "$TMP/no-mpv"
printf '#!/bin/sh\n' > "$TMP/bin/mpv"
chmod +x "$TMP/bin/mpv"

# expect <exit code> <text on stderr> <arguments...>
# RUN_PATH: the PATH the command gets (not this script's)
RUN_PATH=$PATH
expect()
{
	code=$1
	text=$2
	shift 2
	out=$(PATH="$RUN_PATH" "$BIN" "$@" 2>&1 >/dev/null)
	got=$?
	[ "$got" = "$code" ] || fail "'$*' exits $got, not $code"
	[ "$(echo "$out" | wc -l)" = 1 ] || fail "'$*' says more than a line"
	echo "$out" | grep -qF -- "$text" || fail "'$*' says: $out"
}

expect 2 "nothing to play"
expect 2 "nothing to open" open
expect 2 "ctl: toggle" ctl
expect 2 "ctl: toggle" ctl louder
expect 2 "ctl: toggle" ctl seek
expect 2 "ctl: toggle" ctl vol ten
expect 1 "no player is open" ctl toggle
expect 1 "no player is open" ctl status --json
expect 1 "no audio files there" open "$TMP/empty"
RUN_PATH="$TMP/no-mpv"
expect 1 "mpv is not installed" open "$TMP/empty"
expect 1 "mpv is not installed" "$TMP/empty"

out=$("$BIN" open "$TMP/nowhere.flac" 2>&1)
[ $? = 1 ] || fail "a missing file should exit 1"
echo "$out" | grep -q "no such file: $TMP/nowhere.flac" || fail "said: $out"

# audio: by name, from arguments or stdin; exit 1 when none is audio
out=$("$BIN" audio a.FLAC notes.txt "b c.ogg" dir.mp3/readme)
[ "$out" = "a.FLAC
b c.ogg" ] || fail "audio said: $out"
out=$(printf '%s\n' x.jpg "./d e.opus" y | "$BIN" audio)
[ "$out" = "./d e.opus" ] || fail "audio on stdin said: $out"
"$BIN" audio notes.txt >/dev/null && fail "audio: exit 0 for no song"
"$BIN" audio </dev/null && fail "audio: exit 0 for nothing"

"$BIN" --help | grep -q "wamp open FILE" || fail "no help"
[ -z "$(ls "$HOME")" ] || fail "something was written in HOME"
echo "pass"
