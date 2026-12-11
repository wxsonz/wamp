# CONTRACT: core/cover/

## Job
Picks a track's cover picture among its folder's files, and places the
rendered picture in its box on screen.

(One folder for both: they are the two pure halves of "show the cover",
and `sys/art` is the only caller of either.)

## Owns
- `core/cover/`. It keeps no data.

## Publishes (`core/cover/cover.h`)
- `int32_t cover_pick(const char *const *names, uint32_t count,
  const char *track, t_cover_pass pass)`: the index in `names` of the
  picture to use, or -1. `track` is the track's file name.
  - `COVER_PASS_OWN`: a picture named like the track (`song.flac`,
    `song.jpg`).
  - `COVER_PASS_FOLDER`: the folder's cover, by name.
- `void cover_put(t_text *out, const t_cover_in *in)`: terminal text
  that blanks `in->box` and shows `in->data` (chafa's output, kind
  `in->kind`) centred in it.
- `void cover_put_clear(t_text *out, const t_cover_in *in)`: text that
  takes the shown picture `in->data` away, where blanking cells isn't
  enough (the kitty kinds). `in->box` is not read.

## Uses
- `core/text/`

## Behaviours (one test each)
- **B1** Pictures are files ending in jpg, jpeg, png, webp, bmp or gif,
  any letter case. `OWN` matches the track's name without extension,
  ignoring case. `FOLDER` prefers a file named exactly `cover`, then
  `folder`, `front`, `albumart`, `album`, `art`, `artwork`, `thumb`;
  failing that, a name that contains one of those words, in the same
  order. Two candidates of the same rank: the one that sorts first.
  No candidate: -1.
- **B2** `cover_put` with symbols writes each line of the picture at its
  own row, the picture centred in the box (by its line count and the
  cells of its first line, colour codes not counted), never more lines
  than the box has rows, after blanking every cell of the box.
- **B3** `cover_put` with kitty first deletes the pictures on screen,
  then writes the data at the cell that centres the size chafa states
  in its header (`c=`, `r=`). Sixel data is written at the box's corner.
  `cover_put_clear` writes the kitty delete for kitty and nothing for
  sixel, symbols and off.
- **B4** Kitty through tmux (`COVER_KITTY_TMUX`: chafa wrapped every
  kitty command for tmux and added the rows of placeholder letters that
  stand for the picture). `cover_put` writes it whole, centred like
  B3, without the newline chafa ends it with (at the bottom row it
  would scroll the screen). Taking it away deletes only the picture
  with the id in its header (`i=`), wrapped for tmux, so the pictures
  of other panes stay; no id, nothing written.
- **B5** Kitty through tmux: chafa's wrappers are joined (one ends
  where the next starts: that seam is left out), so the terminal gets
  the same kitty commands in few wrappers instead of thousands. A
  wrapper is closed once it holds `COVER_TMUX_WRAP_CAP` bytes: tmux
  drops one longer than its input buffer (1 MiB). Why: tmux sets the
  terminal's modes again after every wrapper, and ghostty asks the
  compositor for a pointer shape at every mouse-mode flip; the
  thousands of a big cover filled its socket and it exited, taking
  every window with it.

## Rules here
- core: no I/O, no malloc, no globals. chafa and ffmpeg run in `sys/art`.

## Done when
- `ctest --test-dir build -R '^core/cover/'` and `make check` pass
