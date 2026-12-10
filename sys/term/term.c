/* sys/term/term.c: the terminal the player draws in: raw keys, the
** second screen, mouse reports, its size. sys/term/CONTRACT.md */
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "sys/term/term.h"

/* second screen, no cursor, no line wrap, mouse: presses, drags, SGR */
#define ENTER "\033[?1049h\033[?25l\033[?7l\033[?1000h\033[?1002h\033[?1006h"
/* the same, undone in reverse; then the title the shell had */
#define LEAVE "\033[?1006l\033[?1002l\033[?1000l\033[?7h\033[?25h" \
	"\033[?1049l\033]2;\a"

bool	term_open(t_term *term)
{
	struct termios	raw;

	term->is_open = false;
	if (!isatty(0) || !isatty(1) || tcgetattr(0, &term->saved) != 0)
		return (false);
	raw = term->saved;
	cfmakeraw(&raw);
	if (tcsetattr(0, TCSADRAIN, &raw) != 0)
		return (false);
	term->is_open = true;
	term_write(ENTER, strlen(ENTER));
	return (true);
}

void	term_close(t_term *term)
{
	if (!term->is_open)
		return ;
	term_write(LEAVE, strlen(LEAVE));
	tcsetattr(0, TCSADRAIN, &term->saved);
	term->is_open = false;
}

void	term_read_size(t_term_size *out)
{
	struct winsize	size;

	memset(out, 0, sizeof(*out));
	out->cols = 80;
	out->rows = 24;
	if (ioctl(1, TIOCGWINSZ, &size) != 0 || size.ws_col == 0
		|| size.ws_row == 0)
		return ;
	out->cols = size.ws_col;
	out->rows = size.ws_row;
	out->cell_w_px = size.ws_xpixel / size.ws_col;
	out->cell_h_px = size.ws_ypixel / size.ws_row;
}

/* false when the terminal is gone (its window was closed) */
bool	term_write(const char *bytes, size_t n)
{
	ssize_t	wrote;

	while (n > 0)
	{
		wrote = write(1, bytes, n);
		if (wrote < 0 && errno != EINTR && errno != EAGAIN)
			return (false);
		if (wrote > 0)
		{
			bytes += wrote;
			n -= (size_t)wrote;
		}
	}
	return (true);
}
