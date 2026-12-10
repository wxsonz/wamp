# CONTRACT: core/layout/

## Job
Places every part of the screen for one window size.

## Owns
- `core/layout/`; every field of `t_layout`.

## Publishes (`core/layout/layout.h`)
- `void layout_place(t_layout *out, const t_layout_in *in)`
- `t_layout_part layout_hit(const t_layout *layout, int32_t x, int32_t y)`:
  the part at that cell, or `LAYOUT_NONE`.
- `t_layout_in`: `cols`, `rows`; `cell_w_px`, `cell_h_px` (0 = unknown);
  `has_cover` (the terminal can show a picture); `shows_help`;
  `has_queue` (more than one track); `duration_s`.

## Uses
- `core/types.h`: `t_layout`, `t_box`, `t_layout_part`

## Behaviours (one test each)
- **B1** At 92x22 with a cover and a queue, every part is placed: cover,
  info, queue head and list, both times, the bar, six buttons, the
  volume bar, the hint. Every box lies inside the window and no two
  overlap. The bar, controls and hint are the last three rows inside
  the margin.
- **B2** Below 16 columns or 3 rows `is_too_small` is set and nothing
  is placed. From there up, parts appear as room allows and never
  overlap or leave the window: checked for every size from 1x1 to
  120x40, with and without cover, queue and help.
- **B3** `layout_hit` gives the part whose box holds the cell, and
  `LAYOUT_NONE` for the cover, the info and any empty cell.
- **B4** The cover is as tall as the body and as wide as makes it square
  on screen (`cell_ratio_pct`: a cell's width as a percentage of its
  height; 50 when unknown, kept within 30-80), but never wider than 45 %
  of the window. With help showing there is no cover, info or list.

## Fields (writer: core/layout)
| Field | Type | Unit | Readers | Meaning |
|---|---|---|---|---|
| `is_too_small` | bool | - | draw | nothing fits; draw says so |
| `has_short_labels` | bool | - | draw | "shuf", "rep" for the long words |
| `cols`, `rows` | int32 | cells | draw | the window |
| `cell_ratio_pct` | int32 | % | sys/art | cell width / height |
| `time_cols` | int32 | cells | draw | width of one time label |
| `body` | t_box | cells | draw | all rows above the bar |
| `cover`, `info`, `head`, `help` | t_box | cells | draw, sys/art | `w == 0`: absent |
| `time_left`, `time_right` | t_box | cells | draw | the two time labels |
| `part[]` | t_box | cells | draw, ui | by `t_layout_part`; `w == 0`: absent |

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/layout/'` and `make check` pass
