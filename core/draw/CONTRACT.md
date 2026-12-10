# CONTRACT: core/draw/

## Job
Renders the player's state as text: the screen, and the status line.

## Owns
- `core/draw/`. It keeps no data: the same input gives the same text.

## Publishes (`core/draw/draw.h`)
- `void draw_frame(t_text *out, const t_draw_in *in)`: the whole screen
  as terminal escape text: the window title, then every row.
- `void draw_status(t_text *out, const t_mpv *mpv, bool as_json)`: one
  line, for `wamp ctl status` (shapes in `cli/CONTRACT.md`).
- `t_draw_in`: `mpv`, `ui`, `layout`, `now_ms`, `has_art` (a picture is
  on screen in the cover box, so its cells must be left alone).

## Uses
- `core/text/`
- `core/types.h`: `t_mpv`, `t_ui`, `t_layout`

## Behaviours (one test each)
- **B1** A frame shows, each at its box in the layout: title, artist,
  album and year, format; the queue heading and rows, the playing row
  marked `▸`; both times and the bar; the buttons, the shuffle and
  repeat words, the volume. With nothing loaded the title reads
  "nothing playing" and the times are 0:00.
- **B2** No row is ever wider than the window, whatever the text (long,
  wide or broken names) and whatever the size: checked for every size
  from 1x1 to 100x30. A window too small says so on row 1.
- **B3** Every frame redraws every cell of the window, with one
  exception: when `has_art` is set, nothing is written inside the cover
  box. Without art the cover box holds a frame with `♪`.
- **B4** With `ui->shows_help` the body lists the keys. While
  `now_ms < ui->toast_until_ms` the hint row shows the toast instead of
  the hint.
- **B5** `draw_status` writes `playing`, `paused` or `stopped`, then
  title, `pos/duration` and volume, tab-separated; with `as_json` one
  JSON object with the fields in `cli/CONTRACT.md`.

## Rules here
- core: no I/O, no malloc, no globals.
- Colours are the terminal's own palette (blue as the accent, bright
  black for dim), so the theme of the day applies.
- A title that is just the file's name loses its extension.

## Done when
- `ctest --test-dir build -R '^core/draw/'` and `make check` pass
