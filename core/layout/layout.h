/* core/layout/layout.h: where every part of the screen goes.
** core/layout/CONTRACT.md */
#ifndef LAYOUT_H
# define LAYOUT_H

# include "core/types.h"

typedef struct s_layout_in
{
	int32_t	cols;
	int32_t	rows;
	int32_t	cell_w_px;
	int32_t	cell_h_px;
	bool	has_cover;
	bool	shows_help;
	bool	has_queue;
	double	duration_s;
}	t_layout_in;

void			layout_place(t_layout *out, const t_layout_in *in);
t_layout_part	layout_hit(const t_layout *layout, int32_t x, int32_t y);

#endif
