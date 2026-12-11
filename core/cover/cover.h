/* core/cover/cover.h: which picture is a track's cover, and where a
** rendered one goes on screen. core/cover/CONTRACT.md */
#ifndef COVER_H
# define COVER_H

# include "core/types.h"

/* the bytes one tmux wrapper holds before it is closed: half of tmux's
** input buffer, past which tmux drops the wrapper whole */
# define COVER_TMUX_WRAP_CAP 524288

typedef enum e_cover_pass
{
	COVER_PASS_OWN,
	COVER_PASS_FOLDER,
	COVER_PASS_COUNT
}	t_cover_pass;

typedef struct s_cover_in
{
	t_cover_kind	kind;
	const char		*data;
	t_box			box;
}	t_cover_in;

int32_t	cover_pick(const char *const *names, uint32_t count,
			const char *track, t_cover_pass pass);
void	cover_put(t_text *out, const t_cover_in *in);
void	cover_put_clear(t_text *out, const t_cover_in *in);

#endif
