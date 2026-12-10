/* sys/paths/paths.h: where the player's own files go.
** sys/paths/CONTRACT.md */
#ifndef PATHS_H
# define PATHS_H

# include <stdbool.h>
# include <stddef.h>

bool	paths_runtime(char *out, size_t cap, const char *name);
bool	paths_state(char *out, size_t cap, const char *name);

#endif
