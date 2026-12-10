/* core/mpv/mpv.h: mpv's JSON IPC: its messages in, asks out.
** core/mpv/CONTRACT.md */
#ifndef MPV_H
# define MPV_H

# include "core/types.h"

void	mpv_init(t_mpv *mpv);
void	mpv_apply(t_mpv *mpv, const char *line);
bool	mpv_is_synced(const t_mpv *mpv);
void	mpv_ask_observe(t_text *out);
void	mpv_ask(t_text *out, t_mpv_ask ask, double value);
void	mpv_ask_load(t_text *out, const char *list_path, int32_t start);

#endif
