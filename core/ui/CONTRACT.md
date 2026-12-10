# CONTRACT: core/ui/

## Job
Decides what each key and mouse event means for the player.

## Owns
- `core/ui/`; every field of `t_ui` (the highlighted track, the scroll
  place, help, the toast, a drag in progress).

## Publishes (`core/ui/ui.h`)
- `void ui_init(t_ui *ui)`
- `void ui_sync(t_ui *ui, const t_ui_view *view)`: run once per loop,
  before drawing: follows what mpv did since the last time.
- `void ui_event(t_ui *ui, const t_ui_view *view,
  const t_keys_event *event, t_text *asks)`: one event. What mpv must do
  is appended to `asks` as lines (FLOW-2); `t_mpv` is never written here.
- `t_ui_view`: `mpv`, `layout` (the one on screen when the event
  happened), `now_ms` (any clock that only goes forward).

## Uses
- `core/mpv/`: `mpv_ask`
- `core/layout/`: `layout_hit`

## Keys
| Key | Does |
|---|---|
| `space` `p` | play / pause |
| `h` `l`, Left Right | seek 5 s back / on |
| `H` `L`, Shift+Left Shift+Right | seek 30 s back / on |
| `0`, Home | start of the track |
| `1`-`9` | jump to 10-90 % |
| `j` `k`, Down Up | highlight the next / previous track |
| `gg`, `G`, End | highlight the first / last track |
| Ctrl-d Ctrl-u, PageDown PageUp | half a list down / up |
| Enter | play the highlighted track |
| `n` `N` | next / previous track |
| `-` `+` (`=`) | volume down / up 5 |
| `m` `r` `s` | mute; repeat off, all, one; shuffle on, off |
| `?` | show the keys (any key closes them) |
| `q`, Ctrl-c | quit |

## Behaviours (one test each)
- **B1** Play/pause asks `TOGGLE` while a track plays; when mpv stopped
  at the end of the last track it asks `SEEK_START` then `PLAY`; when
  nothing is loaded it asks `PLAY_INDEX` of the highlighted track.
  Seeking and the digit jumps ask nothing while nothing is loaded.
- **B2** `j`/`k`/`gg`/`G`/half-page moves change only the highlight,
  kept inside the queue; Enter asks `PLAY_INDEX` of it then `PLAY`.
  `ui_sync` moves the highlight to the track that started playing and
  scrolls so the highlight shows.
- **B3** A press on the bar asks `SEEK_PERCENT` of where it landed (0 at
  the bar's first cell, 100 at its last); dragging keeps seeking, also
  past either end (kept to 0-100); after the release, moving does
  nothing. The volume bar works the same way with `VOLUME_SET`.
- **B4** A press on a list row highlights it; a second press on the same
  row within 450 ms plays it. The wheel over the list scrolls it by 2
  rows and stops following; anywhere else it asks `VOLUME_ADD` of 2.
- **B5** Buttons ask what their key asks. `n` on the last track of a
  queue that doesn't repeat asks nothing and says "last track"; `N` on
  the first asks `SEEK_START`. `r` goes off, all, one, off through
  `LOOP_QUEUE` and `LOOP_FILE`; `s` asks `SHUFFLE` then `UNSHUFFLE`, and
  a queue with other files turns the shuffle mark off.
- **B6** `q` and Ctrl-c set `wants_quit`, also from the keys screen.
  `?` shows the keys; while they show, any other key or a press only
  closes them. A track mpv could not play
  (its `error_count` grew) puts "can't play that file" in the toast.

## Fields (writer: core/ui)
| Field | Type | Unit | Readers | Meaning |
|---|---|---|---|---|
| `sel`, `top` | int32 | tracks | draw | highlighted row, first row shown |
| `is_shuffled` | bool | - | draw | the shuffle mark |
| `shows_help` | bool | - | draw, cli | the keys are on screen |
| `wants_quit` | bool | - | cli | the user asked to leave |
| `toast`, `toast_until_ms` | text, uint64 | ms | draw, cli | a short message and when it ends |

Invariants after `ui_sync`: `0 <= sel < queue_count` (0 when empty);
`0 <= top <= max(0, queue_count - list rows)`.

## Rules here
- core: no I/O, no malloc, no globals. The time comes in as `now_ms`.
- The amounts (5 s, 30 s, 5 %, 450 ms...) are the named constants at
  the top of `ui.c`: nobody tunes them from outside, so they are not a
  data file.

## Done when
- `ctest --test-dir build -R '^core/ui/'` and `make check` pass
