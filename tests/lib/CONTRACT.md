# CONTRACT: tests/lib/

## Job
What the tests share, and the rules of the code book a script can hold.

## Owns
- `tests/lib/`

## Publishes
- `wtest.h`: `CHECK(cond)`, `CHECK_TEXT(got, want)` for the C tests: on
  failure they print file, line and both values, and the test exits 1.
- `smoke.sh`: sourced by the scripts in `tests/smoke` and `tests/cli`:
  temporary XDG folders, a private tmux server, an `mpv` that makes no
  sound, and `wait_for`, `screen`, `fail`.
- `columns`: no line of ours is wider than 80 columns (tab = 4).
- `core_pure`: nothing in `core/` reads or writes the outside world or
  keeps a global.
- `contracts`: every folder has a `CONTRACT.md`, and every behaviour of
  a `core/` contract has its test file.

`make rules` runs the three scripts; `make check` includes it.

## Behaviours
- **B1** Each script prints `<name>: pass` and exits 0, or prints what
  broke the rule, with file and line, and exits 1.
- **B2** A test script never touches the real home, the real tmux or
  the real sound card: PROOF-9.
