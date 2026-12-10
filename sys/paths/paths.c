/* sys/paths/paths.c: where the player's own files go (XDG base dirs).
** sys/paths/CONTRACT.md */
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "sys/paths/paths.h"

/* <dir>/wamp/<name>, the folder made if it isn't there */
static bool	join(char *out, size_t cap, const char *dir, const char *name)
{
	int	wrote;

	wrote = snprintf(out, cap, "%s/wamp", dir);
	if (wrote < 0 || (size_t)wrote >= cap)
		return (false);
	mkdir(dir, 0700);
	mkdir(out, 0700);
	wrote = snprintf(out, cap, "%s/wamp/%s", dir, name);
	return (wrote >= 0 && (size_t)wrote < cap);
}

bool	paths_runtime(char *out, size_t cap, const char *name)
{
	char		fallback[64];
	const char	*dir;

	dir = getenv("XDG_RUNTIME_DIR");
	if (dir == NULL || dir[0] != '/')
	{
		snprintf(fallback, sizeof(fallback), "/tmp/wamp-%u",
			(unsigned int)getuid());
		dir = fallback;
	}
	return (join(out, cap, dir, name));
}

bool	paths_state(char *out, size_t cap, const char *name)
{
	char		fallback[4096];
	const char	*dir;
	const char	*home;

	dir = getenv("XDG_STATE_HOME");
	home = getenv("HOME");
	if (dir == NULL || dir[0] != '/')
	{
		if (home == NULL || home[0] != '/')
			return (false);
		snprintf(fallback, sizeof(fallback), "%s/.local", home);
		mkdir(fallback, 0700);
		snprintf(fallback, sizeof(fallback), "%s/.local/state", home);
		dir = fallback;
	}
	return (join(out, cap, dir, name));
}
