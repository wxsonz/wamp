# CONTRACT: sys/art/

## Job
Gets the playing track's cover onto the screen without making the
player wait for it.

## Owns
- `sys/art/`; a `t_art` (the job running, the rendered picture, whether
  it is on screen); the cells of the layout's cover box while
  `is_shown`.

## Publishes (`sys/art/art.h`)
- `void art_open(t_art *art)`: picks how this terminal shows pictures
  (`art->kind`); `COVER_OFF` when chafa isn't installed.
- `void art_close(t_art *art)`: stops a running job, frees.
- `void art_want(t_art *art, const char *path, const t_layout *layout)`:
  "this track's cover, in this box". Called every loop; does something
  only when the track or the box changed. An empty path or an absent
  box means "none".
- `void art_read(t_art *art)`: call when `art->fd` is readable.
- `void art_show(t_art *art)`: writes a picture that became ready.
- `void art_drop(t_art *art)`: the screen was cleared: show it again.
- `art->fd` (to poll; -1 when no job runs), `art->is_shown` (for
  `core/draw`'s `has_art`), `art->kind`, `art->dropped`.

## Uses
- `core/cover/`: `cover_pick`, `cover_put`, `cover_put_clear`
- `sys/exec/`, `sys/files/`, `sys/term/`
- programs: `chafa` (renders), `ffmpeg` (takes the picture out of a
  track). Both optional: decisions/001. `tmux`, when inside it.

## Behaviours
- **B1** The picture is looked for in this order: a file beside the
  track with the track's name; the picture inside the track; the
  folder's cover file (`core/cover` B1). The first that renders wins.
- **B2** A track with no picture anywhere leaves `is_shown` false, so
  the frame's own placeholder stays.
- **B3** A new track or box while a job runs stops that job; the old
  picture is taken off the screen at once.
- **B4** A rendered picture bigger than `ART_DATA_CAP` is given up and
  counted in `dropped`.
- **B5** The kind follows `TERM`: kitty's protocol for ghostty and
  kitty, sixel for foot, coloured letters anywhere else. Inside tmux
  (`TERM` says so and `TMUX` is set) tmux is asked, once, what terminal
  it is shown in and whether the pane has `allow-passthrough`: ghostty
  or kitty with passthrough gives a real picture through tmux
  (`COVER_KITTY_TMUX`), anything else coloured letters. (`TMUX` alone
  decides nothing: a window opened from inside tmux inherits it.)
- **B7** chafa 1.14 (Ubuntu 24.04) has no `--probe` option and stops at
  it: the option is passed only when `chafa --help` lists it.
- **B6** With `allow-passthrough on` (not `all`) tmux drops a picture
  sent while the pane is not on screen: a track that changes in a
  hidden tmux window shows the picture before it until the next track
  or resize. Not handled: nobody hit it yet.

(B1, B2, B7 and the letters of B5 are exercised by `tests/smoke/`; B3,
B4 and the picture kinds of B5 have no test.
How a picture looks is a check for the human: README, "Look checks".)

## Rules here
- No job blocks the loop: chafa and ffmpeg run as children and their
  output is read as it comes.
