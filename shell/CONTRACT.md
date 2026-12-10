# CONTRACT: shell/

## Job
Makes a song's path a command at a bash prompt: `./song.flac` plays it
in that terminal.

## Owns
- `shell/`; in a shell that sourced it: the Enter key (`\C-m`, and
  `\C-j`: what a typed-ahead Enter arrives as) of the emacs keymap, the completion of a line's first word (`complete -I`),
  and the two functions named `__wamp_*`.

## Publishes
- `shell/wamp.bash`: sourced from `~/.bashrc`; installed to
  `$PREFIX/share/wamp/wamp.bash`.

## Uses
- `wamp audio` (`cli/CONTRACT.md`): which names are songs. The
  list of audio extensions stays in `core/queue`, nowhere else.

## Behaviours (one test each, in `tests/shell/`)
- **B1** Enter on a line that is nothing but the path of one existing
  audio file runs `wamp <that line>`: bare (`song.flac`), with a
  folder (`./song.flac`, `~/Music/song.flac`), with backslashes or one
  pair of quotes around it; also when it was typed ahead, while the
  command before it was still running. The line bash runs, shows and
  keeps in its history is the rewritten one. Tab completes such a path as the first
  word: with a slash in it, songs are offered beside the programs and
  folders bash offers; without one, songs are offered only when no
  command matches.
- **B2** Every other line runs exactly as typed: commands, several
  words, a file that is not audio (bash's own "Permission denied"), a
  line continued over several rows. Commands still complete with Tab.

## Rules here
- The line is never `eval`ed or expanded to look at it: a `$(...)` in
  it runs once, when bash runs the line, not before.
- It fails open: without `wamp` on `PATH`, or in a shell that is
  not interactive, nothing changes.
- To run a song's path as typed (and get bash's "Permission denied"),
  put `command` in front of it.
- bash in vi mode: the Enter key there is not bound, so only Tab helps.

## Done when
- `make test-shell` and `make check` pass
