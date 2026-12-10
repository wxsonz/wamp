# CONTRACT: sys/de_sway/

## Job
Does what only sway can do for the player (APP-6).

## Owns
- `sys/de_sway/`

## Publishes (`sys/de_sway/de_sway.h`)
- `void de_sway_raise(const char *app_id)`: brings the window with that
  app id to the workspace in view and gives it the keyboard.

## Uses
- `sys/exec/`

## Behaviours
- **B1** Under sway (`SWAYSOCK` set, `swaymsg` installed) it runs one
  `swaymsg`; pinned by `tests/cli/B1_open_records_a_window.sh`.
- **B2** Anywhere else it does nothing: the player works without it.
