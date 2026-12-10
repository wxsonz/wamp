# CONTRACT: core/keys/

## Job
Turns the bytes a terminal sends into key and mouse events.

## Owns
- `core/keys/`; `t_keys` (the start of a sequence still waiting for its
  end) and every `t_keys_event` it fills.

## Publishes (`core/keys/keys.h`)
- `void keys_parse(t_keys *keys, const char *bytes, size_t n,
  t_keys_out *out)`: `n` is at most `KEYS_INPUT_CAP`. `out` holds the
  events these bytes complete, at most `KEYS_EVENT_CAP`.
- `t_keys_out`: `event[]`, `count`.

## Uses
- `core/types.h`: `t_keys`, `t_keys_event`, `t_keys_kind`, `t_keys_code`

## Behaviours (one test each)
- **B1** A letter is a `KEYS_KEY` whose `code` is its Unicode code point
  (UTF-8 is decoded: `ท` is 0x0e17). Arrows, Home, End, PageUp and
  PageDown come as their `t_keys_code`, in both `ESC [` and `ESC O`
  forms; Shift+Left and Shift+Right have their own codes. Escape alone
  is code 0x1b. A sequence that means nothing here gives no event.
- **B2** SGR mouse reports (`ESC [ < b ; x ; y M` or `m`) give
  `KEYS_PRESS` for the left button going down, `KEYS_DRAG` for moving
  with it held, `KEYS_RELEASE` for any button going up, and
  `KEYS_WHEEL_UP` / `KEYS_WHEEL_DOWN`, each with the cell `x`, `y`.
  Other buttons going down give no event.
- **B3** A sequence cut by the end of the bytes is kept in `keys` and
  finished by the next call, however the bytes are split. One exception:
  a lone ESC as the last byte is the Escape key at once.
- **B4** More than `KEYS_EVENT_CAP` events in one call: the rest are
  dropped and counted in `keys->dropped`. A sequence start longer than
  `KEYS_PENDING_CAP` is dropped and counted the same way.

## Fields
| Field | Type | Unit | Readers | Meaning |
|---|---|---|---|---|
| `t_keys_event.kind` | `t_keys_kind` | - | ui | what happened |
| `t_keys_event.code` | `uint32_t` | - | ui | code point or `t_keys_code` |
| `t_keys_event.x`, `.y` | `int32_t` | cells from 1 | ui | where (mouse only) |
| `t_keys.dropped` | `uint32_t` | events | cli | lost to a full buffer |

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/keys/'` and `make check` pass
