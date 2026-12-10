# CONTRACT: core/mpv/

## Job
Speaks mpv's JSON IPC: mirrors its messages into `t_mpv` and writes the
lines that ask it to do things.

## Owns
- `core/mpv/`; every field of `t_mpv`. Nobody else writes one: to change
  what plays, a folder appends an ask (FLOW-2) and mpv's answer comes
  back through `mpv_apply`.

## Publishes (`core/mpv/mpv.h`)
- `void mpv_init(t_mpv *mpv)`: nothing loaded, idle.
- `void mpv_apply(t_mpv *mpv, const char *line)`: one line mpv sent.
- `bool mpv_is_synced(const t_mpv *mpv)`: every observed property has
  arrived at least once.
- `void mpv_ask_observe(t_text *out)`: the lines that make mpv report
  every property `mpv_apply` mirrors.
- `void mpv_ask(t_text *out, t_mpv_ask ask, double value)`: one line.
  `value` is used by `SEEK` (seconds, relative), `SEEK_PERCENT` (0-100),
  `VOLUME_ADD`, `VOLUME_SET`, `PLAY_INDEX` (whole numbers) and
  `LOOP_FILE`, `LOOP_QUEUE` (0 = off, else on).
- `void mpv_ask_load(t_text *out, const char *list_path, int32_t start)`:
  replace the queue with the playlist file and play its entry `start`.

Example: `mpv_ask(out, MPV_ASK_SEEK, -5)` appends
`{"command":["seek",-5.000,"relative"]}` and a newline.

## Uses
- `core/json/`, `core/text/`

## Behaviours (one test each)
- **B1** A `property-change` line sets its field: `pause`, `duration`,
  `volume`, `mute`, `media-title`, `path`, the artist/album/date tags,
  `loop-file`, `loop-playlist`, `idle-active`, `eof-reached`, codec,
  sample rate, bitrate. A line with no `data` (the property went away)
  resets the field to empty, 0 or false. A new `path` sets `pos_s` to 0.
  The reply to `MPV_ASK_POS` sets `pos_s`.
- **B2** A `playlist` change mirrors the queue: `queue_name[i]` is entry
  i's file name without folder or extension, `queue_cur` the entry
  marked current (-1 for none), `queue_set_hash` the same for the same
  files in any order. Entries past `QUEUE_CAP` are counted in
  `queue_dropped`; a name longer than `QUEUE_NAME_CAP` is cut between
  letters.
- **B3** `mpv_ask` and `mpv_ask_load` write exactly the lines in
  `tests/core/mpv/B3_*.c`, each ending in a newline; a path is escaped
  as a JSON string.
- **B4** `shutdown` sets `is_gone`; `end-file` with reason `error` adds
  1 to `error_count`. Any other line, and anything that isn't JSON,
  changes nothing.
- **B5** `mpv_is_synced` is false until every line `mpv_ask_observe`
  asked for has been answered once, then true.

## Fields (writer: core/mpv)
| Field | Type | Unit | Readers | Meaning |
|---|---|---|---|---|
| `is_idle` | bool | - | ui, draw, layout, cli | no file is loaded |
| `is_paused`, `is_muted` | bool | - | ui, draw, cli | as mpv says |
| `is_at_end` | bool | - | ui, draw | stopped at the last track's end |
| `is_gone` | bool | - | cli | mpv said it is shutting down |
| `loops_file`, `loops_queue` | bool | - | ui, draw | repeat one / all |
| `pos_s`, `duration_s` | double | s | draw, cli | mirrored, never added to |
| `volume_pct` | int32 | % | draw, cli | 0 to 130 |
| `samplerate_hz`, `bitrate_bps` | int32 | Hz, bit/s | draw | 0 = unknown |
| `error_count` | uint32 | files | ui | tracks mpv could not play |
| `queue_count`, `queue_cur` | uint32, int32 | tracks | ui, draw, cli | mirrored part of the queue |
| `queue_dropped` | uint32 | tracks | draw | past `QUEUE_CAP` |
| `queue_set_hash` | uint64 | - | ui | changes when the files change |
| `title`, `artist`, `album`, `date`, `codec`, `path` | text | UTF-8 | draw, cli | empty = unknown |
| `queue_name[i]` | text | UTF-8 | draw | shown name of track i |

Invariants: `queue_count <= QUEUE_CAP`; `queue_cur < queue_count`.

## Rules here
- core: no I/O, no malloc, no globals. The socket is `sys/ipc`'s.

## Done when
- `ctest --test-dir build -R '^core/mpv/'` and `make check` pass
