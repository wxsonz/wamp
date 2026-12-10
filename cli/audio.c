/* cli/audio.c: `wamp audio`: which of these names are songs.
** What shell/wamp.bash asks, so the list of audio extensions
** lives in one place. cli/CONTRACT.md */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "cli/cli.h"
#include "core/queue/queue.h"

static int	say_if_audio(const char *name);

int	cli_audio(int count, char **names)
{
	char	line[PATH_MAX + 2];
	size_t	len;
	bool	is_rest;
	bool	has_end;
	int		found;
	int		i;

	found = 0;
	/* 1. the names given as arguments */
	for (i = 0; i < count; i++)
		found += say_if_audio(names[i]);
	/* 2. or, with none, one name per line on stdin; a line too long
	**    to be a path is skipped whole */
	is_rest = false;
	while (count == 0 && fgets(line, sizeof(line), stdin) != NULL)
	{
		len = strcspn(line, "\n");
		has_end = (line[len] == '\n');
		line[len] = '\0';
		if (!is_rest && has_end)
			found += say_if_audio(line);
		is_rest = !has_end;
	}
	if (found == 0)
		return (CLI_FAILED);
	return (CLI_OK);
}

/* 1 when name is an audio file's, after writing it on a line */
static int	say_if_audio(const char *name)
{
	if (!queue_is_audio(name))
		return (0);
	puts(name);
	return (1);
}
