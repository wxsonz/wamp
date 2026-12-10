# CONTRACT: sys/exec/

## Job
Starts other programs: the one place in the project that does.

## Owns
- `sys/exec/`; the file named by `WAMP_RECORD`, when a test set it.

## Publishes (`sys/exec/exec.h`)
- `pid_t exec_start(const t_exec_job *job)`: starts `job->argv` (found on
  `PATH`). Returns the child's pid, -1 when it could not fork, or 0 when
  the call was recorded instead of made.
- `int exec_wait(pid_t pid)`: waits; the exit code, or -1 (killed, not
  ours, or pid <= 0).
- `void exec_stop(pid_t pid)`: SIGTERM, then waits.
- `bool exec_has(const char *program)`: is it on `PATH`?

## Behaviours
- **B1** The child gets `stdin_fd` and `stdout_fd` as its stdin and
  stdout (/dev/null for -1), /dev/null as stderr, default signals, and
  no other fd of ours (every fd we open is close-on-exec).
- **B2** `is_detached`: the child leads its own session, so it outlives
  the terminal that started it. `dies_with_parent`: the kernel sends it
  SIGTERM when we die, however we die.
- **B3** With `WAMP_RECORD=<file>` set, nothing is started: one
  line is appended to the file, the arguments separated by tabs.
  Example: `swaymsg<TAB>-q<TAB>[app_id="^dev.wamp$"] focus`
  (tested by `tests/cli/B1_open_records_a_window.sh`).
- **B4** A program that isn't installed: the child exits 127;
  `exec_has` is how a caller finds out first and says which one.

## Rules here
- No `system()`, no `popen()`, no shell: arguments go to the program as
  they are.
- An argument list is built with an initialiser (`char *const argv[] =
  {...}`): an array can't be assigned afterwards, so this is the one
  place a declaration carries its value (C-3).
