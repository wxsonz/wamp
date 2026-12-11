# CONTRACT: cli/

## Job
The `wamp` command: reads the arguments, wires `core/` to `sys/`,
runs the player's loop. The command is the tool's whole API (APP-5).

## Owns
- `cli/`; these files, and nobody else writes them:
  - `$XDG_RUNTIME_DIR/wamp/mpv.sock`: mpv's socket. It existing
    and answering is what "a player is open" means.
  - `$XDG_RUNTIME_DIR/wamp/queue.m3u`: the queue last asked for.
  - `$XDG_RUNTIME_DIR/wamp/lock`: held while an `open` runs.
  - `$XDG_STATE_HOME/wamp/volume`: the volume at the last quit.

## Publishes (the command)
- `wamp FILE|DIR ...`: play in this terminal.
- `wamp open FILE|DIR ...`: play in a pop-up window; a player
  that is open takes the files instead and comes to the front.
- `wamp ctl WORD [N]`: `toggle` `play` `pause` `next` `prev`
  `stop` `quit` `mute` `shuffle`, `seek N` (seconds, + or -),
  `seekpct N` (0-100), `vol N` (change, + or -), `status [--json]`.
- `wamp audio [NAME ...]`: prints, one per line, the names that
  are audio files by their extension (`core/queue`); the names come
  from stdin, one per line, when none are given. Exit 0 when it printed
  any, else 1. For `shell/wamp.bash`.
- `wamp resume INDEX`: internal: what `open` runs in the new
  window (the queue file is already written).
- `wamp --help`

Exit codes: 0 done; 1 it could not (the reason is one line on stderr);
2 the arguments were wrong.

`ctl status` prints one line: `playing<TAB>Title<TAB>0:12/3:40<TAB>vol
50%`, or just `stopped`. With `--json`, one object:

```json
{"state":"playing","title":"Test Tone 2","artist":"The Sines",
 "album":"Scratch Album","path":"/music/02 - tone 2.flac",
 "position_s":12.000,"duration_s":40.000,"volume_pct":50,
 "is_muted":false,"queue_index":1,"queue_count":5}
```

(on one line; `state` is `playing`, `paused` or `stopped`;
`queue_index` counts from 0 and is -1 when nothing is loaded).

## Uses
- every `core/` folder through its header; `sys/term`, `sys/ipc`,
  `sys/exec`, `sys/files`, `sys/paths`, `sys/art`, `sys/window`,
  `sys/de_sway`
- program: `mpv` (plays; required: decisions/001)

## Behaviours
- **B1** One file: the queue is every audio file of its folder in
  natural order, starting at that file. Several paths: files as given,
  a folder as its audio files. (`tests/smoke/B1`)
- **B2** Keys, the mouse and `ctl` all reach mpv, and the screen follows
  what mpv reports; the screen never claims what mpv hasn't confirmed.
  (`tests/smoke/B1`, `B2`)
- **B3** One player at a time. A second `wamp FILE`, or an `open`,
  loads its files into the mpv that is running. Two `open`s at once
  make one window. `open` leaves only when mpv has answered every line
  of the load: mpv stops reading a client it can't answer, so a socket
  closed sooner loses the lines not yet run. No answer in 5 s: "the
  player did not take the files", exit 1.
  (`tests/smoke/B2`, `tests/cli/B1`)
- **B4** Quitting (`q`, Ctrl-c, `ctl quit`, closing the window, SIGTERM)
  stops the music, puts the terminal back, saves the volume. mpv also
  stops if the player dies without doing any of that. No mpv is ever
  left behind. (`tests/smoke/B1`, `B3`)
- **B5** A missing program is one line naming it: mpv (exit 1), or the
  terminal for `open`. Without chafa or ffmpeg the player works and
  shows no cover. (`tests/cli/B2`)
- **B6** Wrong arguments: one line on stderr, exit 2. `ctl` with no
  player open: "no player is open", exit 1. (`tests/cli/B2`)
- **B7** `audio` judges a name by its last extension, any letter
  case, and never looks at the disk. (`tests/cli/B2`)

## Rules here
- No logic that could live in `core/`: this folder reads, calls, writes.
- mpv starts with `--no-config`: the player behaves the same whatever
  is in `~/.config/mpv`.

## Done when
- `make check` passes
