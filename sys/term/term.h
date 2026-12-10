/* sys/term/term.h: the terminal the player draws in.
** sys/term/CONTRACT.md */
#ifndef TERM_H
# define TERM_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>
# include <termios.h>

typedef struct s_term
{
	struct termios	saved;
	bool			is_open;
}	t_term;

/* cell_w_px, cell_h_px: 0 when the terminal doesn't say */
typedef struct s_term_size
{
	int32_t	cols;
	int32_t	rows;
	int32_t	cell_w_px;
	int32_t	cell_h_px;
}	t_term_size;

bool	term_open(t_term *term);
void	term_close(t_term *term);
void	term_read_size(t_term_size *out);
bool	term_write(const char *bytes, size_t n);

#endif
