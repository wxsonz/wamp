# CONTRACT: sys/ipc/

## Job
Carries lines of text to and from the socket mpv listens on.

## Owns
- `sys/ipc/`; a `t_ipc`'s socket and buffer between `ipc_open` and
  `ipc_close`. What the lines mean is `core/mpv`'s.

## Publishes (`sys/ipc/ipc.h`)
- `bool ipc_open(t_ipc *ipc, const char *socket_path, int32_t wait_ms)`:
  connects, trying again for up to `wait_ms` (0: once).
- `void ipc_close(t_ipc *ipc)`
- `bool ipc_send(t_ipc *ipc, const char *bytes, size_t n)`: all of it,
  or false when the other end is gone.
- `bool ipc_fill(t_ipc *ipc)`: reads what has arrived, without waiting.
  False when the other end closed.
- `bool ipc_wait(t_ipc *ipc, int32_t wait_ms)`: waits for bytes, then
  fills. False on a timeout or a closed socket.
- `char *ipc_take_line(t_ipc *ipc)`: the next whole line, its newline
  replaced by NUL, or NULL. The pointer is good until the next
  `ipc_fill`.
- `ipc->fd`, to poll; `ipc->dropped`, to report.

## Behaviours
- **B1** Lines come out whole and in order however the reads split them.
- **B2** A line longer than `IPC_LINE_CAP` is dropped and counted in
  `dropped`; the lines after it are not lost.
- **B3** A closed socket never raises SIGPIPE: `ipc_send` returns false.

(B1 and B3 are exercised by the smoke test; B2 has no test: it needs a
4 MiB line from a fake mpv. Not built until it breaks: PROOF-2.)
