/* core/queue/queue.h: which of a folder's files play, in what order.
** core/queue/CONTRACT.md */
#ifndef QUEUE_H
# define QUEUE_H

# include "core/types.h"

/* the most names one folder listing holds (sys/files keeps to it) */
# define QUEUE_INPUT_CAP 4096

typedef struct s_queue_in
{
	const char *const	*names;
	uint32_t			count;
	const char			*chosen;
}	t_queue_in;

typedef struct s_queue
{
	const char	*name[QUEUE_CAP];
	uint32_t	count;
	uint32_t	start;
	uint32_t	dropped;
}	t_queue;

void	queue_build(t_queue *out, const t_queue_in *in);
bool	queue_is_audio(const char *name);

#endif
