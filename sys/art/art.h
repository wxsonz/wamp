/* sys/art/art.h: the cover picture: found, rendered by chafa, shown.
** sys/art/CONTRACT.md */
#ifndef ART_H
# define ART_H

# include <sys/types.h>
# include "core/types.h"

/* the most bytes of rendered picture kept: chafa sends 10x20 pixels a
** cell, 4 bytes a pixel, as base64, so this is about 170x90 cells */
# define ART_DATA_CAP 16777216

typedef enum e_art_stage
{
	ART_IDLE,
	ART_OWN_FILE,
	ART_EMBEDDED,
	ART_FOLDER_FILE,
	ART_READY,
	ART_NONE,
	ART_STAGE_COUNT
}	t_art_stage;

typedef struct s_art
{
	t_cover_kind	kind;
	t_art_stage		stage;
	t_box			box;
	int32_t			cell_ratio_pct;
	pid_t			chafa_pid;
	pid_t			ffmpeg_pid;
	int				fd;
	size_t			len;
	bool			is_shown;
	bool			has_probe;
	uint32_t		dropped;
	char			*data;
	char			*placed;
	char			path[MPV_PATH_CAP];
	char			folder_file[MPV_PATH_CAP];
}	t_art;

void	art_open(t_art *art);
void	art_close(t_art *art);
void	art_want(t_art *art, const char *path, const t_layout *layout);
void	art_read(t_art *art);
void	art_show(t_art *art);
void	art_drop(t_art *art);

#endif
