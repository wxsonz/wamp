# CONTRACT: core/json/

## Job
Reads values out of one JSON message held in a NUL-terminated string.

## Owns
- `core/json/`. It keeps no data: every answer points into the caller's
  string or is copied into the caller's buffer.

## Publishes (`core/json/json.h`)
- `const char *json_find(const char *object, const char *key)`: the value
  of `key` in the object that starts at `object`, or NULL. `key` is plain
  ASCII with no escapes (all of mpv's are).
- `const char *json_next(const char *array, const char *item)`: the first
  item of `array` when `item` is NULL, else the item after `item`; NULL
  at the end.
- `bool json_get_text(const char *value, char *out, size_t cap)`: decodes
  a JSON string into `out` as UTF-8.
- `bool json_get_number(const char *value, double *out)`
- `bool json_is_true(const char *value)`

Every `value`, `object` and `array` may be NULL (a missing key): the
answer is then NULL or false.

## Uses
- `core/text/`: `text_init`, `text_putn`, `text_put_cp`

## Behaviours (one test each)
- **B1** `json_find` returns the value of a top-level key, skipping
  nested objects, arrays and strings that hold `{`, `"` or `,`. A key
  that is absent, or a string that is not an object, gives NULL.
- **B2** `json_get_text` decodes `\" \\ \/ \b \f \n \r \t` and `\uXXXX`
  (a surrogate pair becomes one code point). Text longer than `cap - 1`
  bytes is cut between code points; `out` is always NUL-terminated.
  A value that is not a string gives false and an empty `out`.
- **B3** `json_next` walks `[1,"a,b",{"k":[2]},true]` as four items and
  `[]` as none.
- **B4** Broken input (a string or bracket that never closes, an empty
  string, a lone `{`) gives NULL or false and never reads past the NUL.

## Rules here
- core: no I/O, no malloc, no globals.
- Numbers are read with `strtod`, so the program must stay in the "C"
  locale (`cli/` never calls `setlocale`).

## Done when
- `ctest --test-dir build -R '^core/json/'` and `make check` pass
