#!/bin/sh
# tests/cli/B1: what `open` starts when no player is open, read from
# the record instead of opening a window (APP-4). sys/exec B3,
# sys/window B1 B3, cli B1.
set -- "$1"
. "$(dirname "$0")/../lib/smoke.sh"
mkdir -p "$LIB" "$TMP/only-foot" "$TMP/no-terminal"
touch "$LIB/b.flac" "$LIB/a.mp3" "$LIB/c.ogg" "$LIB/notes.txt"
for program in mpv ghostty foot; do
	printf '#!/bin/sh\n' > "$TMP/bin/$program"
	chmod +x "$TMP/bin/$program"
done
cp "$TMP/bin/mpv" "$TMP/bin/foot" "$TMP/only-foot/"
cp "$TMP/bin/mpv" "$TMP/no-terminal/"
RECORD="$TMP/record"
export WAMP_RECORD="$RECORD"

# 1. ghostty: its own process, own app id, 92x22, running `resume 1`
PATH="$TMP/bin" "$BIN" open "$LIB/b.flac" || fail "open failed"
want="ghostty	--gtk-single-instance=false	--class=dev.wamp	--window-width=92	--window-height=22	--confirm-close-surface=false	-e	$BIN	resume	1"
[ "$(cat "$RECORD")" = "$want" ] || fail "ghostty line: $(cat "$RECORD")"
want="$LIB/a.mp3
$LIB/b.flac
$LIB/c.ogg"
[ "$(cat "$XDG_RUNTIME_DIR/wamp/queue.m3u")" = "$want" ] \
	|| fail "queue: $(cat "$XDG_RUNTIME_DIR/wamp/queue.m3u")"

# 2. no ghostty: foot
rm "$RECORD"
PATH="$TMP/only-foot" "$BIN" open "$LIB/c.ogg" "$LIB/a.mp3" \
	|| fail "open with foot failed"
want="foot	-a	dev.wamp	-T	wamp	-W	92x22	-e	$BIN	resume	0"
[ "$(cat "$RECORD")" = "$want" ] || fail "foot line: $(cat "$RECORD")"
want="$LIB/c.ogg
$LIB/a.mp3"
[ "$(cat "$XDG_RUNTIME_DIR/wamp/queue.m3u")" = "$want" ] \
	|| fail "several files are not kept as given"

# 3. neither: say which, start nothing
rm "$RECORD"
out=$(PATH="$TMP/no-terminal" "$BIN" open "$LIB/b.flac" 2>&1)
[ $? = 1 ] || fail "no terminal should exit 1"
echo "$out" | grep -q "install ghostty or foot" || fail "said: $out"
[ ! -e "$RECORD" ] || fail "something was started: $(cat "$RECORD")"
echo "pass"
