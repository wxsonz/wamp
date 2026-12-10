# CONTRACT: sys/paths/

## Job
Says where the player's own files go.

## Owns
- `sys/paths/`; the folders `$XDG_RUNTIME_DIR/wamp/` and
  `$XDG_STATE_HOME/wamp/` (their files belong to `cli/`).

## Publishes (`sys/paths/paths.h`)
- `bool paths_runtime(char *out, size_t cap, const char *name)`:
  `$XDG_RUNTIME_DIR/wamp/<name>`: gone at logout. Without the
  variable: `/tmp/wamp-<uid>/wamp/<name>`.
- `bool paths_state(char *out, size_t cap, const char *name)`:
  `$XDG_STATE_HOME/wamp/<name>`, default
  `~/.local/state/wamp/<name>`: kept between sessions.

Both make the folder (mode 0700) and return false when the path doesn't
fit `cap` or there is no home to put it in.

## Behaviours
- **B1** With `XDG_RUNTIME_DIR` and `XDG_STATE_HOME` pointing into a
  temporary folder, every file the player writes is under it (APP-7,
  PROOF-9; tested by both scripts in `tests/`, which run that way and
  check the real folders stay untouched).

## Rules here
- Never a literal `~/.config` or `/run/user`.
