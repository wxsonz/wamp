# CONTRACT: sys/term/

## Job
Puts the terminal into the state the player draws in, and back.

## Owns
- `sys/term/`; the terminal's mode while a `t_term` is open.

## Publishes (`sys/term/term.h`)
- `bool term_open(t_term *term)`: raw keys, the second screen, hidden
  cursor, no line wrap, mouse reports (press, drag, SGR form). False
  when stdin or stdout is not a terminal; nothing is changed then.
- `void term_close(t_term *term)`: everything back as it was, including
  the window title. Safe to call twice.
- `void term_read_size(t_term_size *out)`: columns, rows, and a cell's
  size in pixels (0 when the terminal doesn't say). 80x24 when asked of
  something that is not a terminal.
- `bool term_write(const char *bytes, size_t n)`: all of it, or false
  when the terminal is gone.

## Behaviours
- **B1** After `term_open` then `term_close`, the terminal is as it was
  (tested by `tests/smoke/B1_play_in_a_terminal.sh`: the shell prompt
  is back and typed keys echo).
- **B2** A closed window makes `term_write` return false instead of
  blocking or raising a signal.
