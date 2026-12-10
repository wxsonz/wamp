# CONTRACT: core/text/

## Job
Builds text into a caller's fixed buffer, measured in terminal columns.

## Owns
- `core/text/`; a `t_text` changes only through these functions

## Publishes (`core/text/text.h`)
- `t_text text_init(char *buf, size_t cap)`: an empty text over `buf`
  (`cap` >= 1).
- `void text_put(t_text *t, const char *s)`, `text_putn(t, s, n)`: append.
- `void text_putf(t_text *t, const char *fmt, ...)`: append `printf` output.
- `void text_put_cp(t_text *t, uint32_t cp)`: append one code point as UTF-8.
- `void text_put_repeat(t_text *t, const char *unit, int32_t count)`:
  append `unit` `count` times (nothing when `count` <= 0).
- `void text_put_json(t_text *t, const char *s)`: append `s` as a JSON
  string, quotes included.
- `int32_t text_put_clip(t_text *t, const char *s, int32_t cols)`: append
  `s` cut to at most `cols` columns; returns the columns used.
- `int32_t text_width(const char *s)`: the columns `s` takes.

## Uses
- `core/types.h`: `t_text`

## Behaviours (one test each)
- **B1** After calls that fit, `data` holds their output in order,
  NUL-terminated, `len` is its length and `full` is false.
- **B2** When an append doesn't fit, the bytes that fit are kept, `data`
  stays NUL-terminated inside `cap`, `full` becomes true and stays true,
  and later appends change nothing.
- **B3** `text_width` counts 2 for East Asian wide letters, 0 for marks
  that sit on the letter before them (Thai vowels and tones above and
  below), 1 for everything else. `"日本"` is 4, `"ที่"` is 1, `"a"` is 1.
- **B4** `text_put_clip` never uses more than `cols` columns. Text that
  had to be cut ends in `…`, which is one of those columns. A control
  byte becomes a space; a byte that is not UTF-8 becomes U+FFFD.
  `cols` <= 0 appends nothing and returns 0.
- **B5** `text_put_json` escapes `"` and `\` with a backslash and bytes
  below 0x20 as `\u00XX`; every other byte is copied as it is.

## Rules here
- core: no I/O, no malloc, no globals.
- The width table covers what my library holds (Latin, Thai, Japanese,
  Chinese, Korean, emoji). It is not all of Unicode: a letter outside it
  counts as 1.

## Done when
- `ctest --test-dir build -R '^core/text/'` and `make check` pass
