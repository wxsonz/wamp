# CONTRACT: sys/window/

## Job
Opens the pop-up terminal window the player runs in.

## Owns
- `sys/window/`

## Publishes (`sys/window/window.h`)
- `pid_t window_open(int32_t start)`: a new terminal window running
  `wamp resume <start>`. Its pid; 0 when the call was only
  recorded (`sys/exec` B3); -1 when no terminal it knows is installed.
- `WINDOW_APP_ID`: the window's app id, `dev.wamp`.

## Uses
- `sys/exec/`

## Behaviours
- **B1** Ghostty when installed, else foot; 92x22 cells; the app id is
  `WINDOW_APP_ID` from the moment the window opens, so a compositor
  rule can float it without a flash of tiling. The exact arguments are
  pinned by `tests/cli/B1_open_records_a_window.sh`.
- **B2** The window is its own session: it stays when the program that
  asked for it (yazi's opener) ends.
- **B3** Neither terminal installed: -1; `cli/` names them.

## Rules here
- Ghostty runs as its own process (`--gtk-single-instance=false`), not
  as a window of the shared one: the shared instance gives every window
  the same app id. Cost: it starts slower, and a theme change made by
  huewire while it is open reaches it only at its next start.
