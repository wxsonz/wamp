/* core/keys/keys.h: key and mouse events from a terminal's bytes.
** core/keys/CONTRACT.md */
#ifndef KEYS_H
# define KEYS_H

# include "core/types.h"

# define KEYS_INPUT_CAP 1024
# define KEYS_EVENT_CAP 256

typedef struct s_keys_out
{
	t_keys_event	event[KEYS_EVENT_CAP];
	size_t			count;
}	t_keys_out;

void	keys_parse(t_keys *keys, const char *bytes, size_t n,
			t_keys_out *out);

#endif
