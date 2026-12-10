/* core/ui/ui.h: what each key and mouse event means for the player.
** core/ui/CONTRACT.md */
#ifndef UI_H
# define UI_H

# include "core/types.h"

typedef struct s_ui_view
{
	const t_mpv		*mpv;
	const t_layout	*layout;
	uint64_t		now_ms;
}	t_ui_view;

void	ui_init(t_ui *ui);
void	ui_sync(t_ui *ui, const t_ui_view *view);
void	ui_event(t_ui *ui, const t_ui_view *view,
			const t_keys_event *event, t_text *asks);

#endif
