# wamp

A terminal music player. mpv is the audio engine, run as a child and
spoken to over its JSON socket; this program is the view: it draws
mpv's state and turns vim keys and the mouse into asks. `wamp
FILE` plays in the terminal it was typed in (what yazi's Enter runs,
and what `./song.flac` becomes with the bash hook); `wamp open
FILE` plays in a floating terminal window instead.

## Code design
Follow my Code Book: ~/_research/software/me/code-book.md
(read it first, then the chapters it names). Kind: desktop (C, desktop).
Check command: `make check`. One folder's tests: `make test-<folder>`.
Differences from the book: none. Outside programs: `decisions/001`.

## Run and check
- build: `make build`; the command: `build/wamp`; `make install`
  puts it in `~/.local/bin`
- check everything: `make check` (gcc and clang with -Werror, every
  test, the same tests under ASan/UBSan, `tests/lib/` rule scripts)
- a test is `tests/<folder path>/B<n>_<name>`: a `.c` program linked
  with `core/`, or a `.sh` script that gets the built command as `$1`.
  Exit 0 = pass, 77 = skipped (tmux, mpv or ffmpeg missing), else fail.
- tests never touch the real session: `tests/lib/smoke.sh` gives each
  script temporary XDG folders, a private tmux server and an mpv with
  no sound; `sys/exec` records instead of running when
  `WAMP_RECORD` is set.

## Layout (one job per folder; each has a CONTRACT.md)
- `core/`: pure C. text (fixed-buffer text, widths), json (reads mpv's
  lines), queue (which files, what order), keys (terminal bytes to
  events), mpv (mirror of mpv's state, the asks), layout (where each
  part goes), ui (what an event means), draw (the frame, the status
  line), cover (which picture, where it goes)
- `sys/`: term, ipc, exec (the only place a program starts), files,
  paths, art (chafa and ffmpeg jobs), window (the pop-up), de_sway
- `cli/`: main (wiring), play (the loop), open, ctl, queue, audio
- `shell/`: `wamp.bash`, sourced from `~/.bashrc`: Enter on a
  line that is one song's path plays it; Tab completes such a path

## How state moves (FLOW-1, FLOW-2)
`t_mpv` is written only by `core/mpv`, from mpv's own messages. A key
never changes it: `core/ui` appends an ask, `cli/play.c` sends it, and
the screen changes when mpv reports back. So the screen can't disagree
with what is playing.

## The top (change first, on purpose)
Every `CONTRACT.md`; `core/types.h`; the published headers;
`cli/CONTRACT.md` (commands, JSON, exit codes); `CMakeLists.txt`,
`Makefile`, `tests/lib/`.

## Where things stand
- v1 works: play here, `open`, `ctl`, keys, mouse, covers, the bash
  hook.
- It stays this small on purpose: a simple player that plays one thing
  easily. No library, search, saved playlists or config file (SHAPE-7).
  Media keys (MPRIS) are the one gap that may be worth filling.
