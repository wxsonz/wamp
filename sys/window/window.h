/* sys/window/window.h: the pop-up terminal window the player runs in.
** sys/window/CONTRACT.md */
#ifndef WINDOW_H
# define WINDOW_H

# include <stdint.h>
# include <sys/types.h>

/* the window's Wayland app id: what a compositor rule matches */
# define WINDOW_APP_ID "dev.wamp"

pid_t	window_open(int32_t start);

#endif
