/* core/draw/draw.h: the player's state as text: screen and status line.
** core/draw/CONTRACT.md */
#ifndef DRAW_H
# define DRAW_H

# include "core/types.h"

typedef struct s_draw_in
{
	const t_mpv		*mpv;
	const t_ui		*ui;
	const t_layout	*layout;
	uint64_t		now_ms;
	bool			has_art;
}	t_draw_in;

void	draw_frame(t_text *out, const t_draw_in *in);
void	draw_status(t_text *out, const t_mpv *mpv, bool as_json);

#endif
