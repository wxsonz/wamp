/* cli/open.c: `wamp open`: the files go to the player that is
** open, or to a new pop-up window. cli/CONTRACT.md */
#include <fcntl.h>
#include <limits.h>
#include <sys/file.h>
#include <unistd.h>
#include "cli/cli.h"
#include "sys/de_sway/de_sway.h"
#include "sys/paths/paths.h"
#include "sys/window/window.h"

/* how long a new window gets to have its mpv listening */
#define WINDOW_START_MS 8000

int	cli_open(int count, char **paths)
{
	char	socket_path[PATH_MAX];
	char	lock_path[PATH_MAX];
	t_ipc	ipc;
	int32_t	start;
	pid_t	window;
	int		lock_fd;
	bool	is_taken;

	/* 1. what must be there */
	if (count == 0)
	{
		cli_say("nothing to open: give it a file or a folder (--help)");
		return (CLI_USAGE);
	}
	if (!cli_has_mpv())
		return (CLI_FAILED);
	if (!paths_runtime(socket_path, sizeof(socket_path), CLI_SOCKET_NAME)
		|| !paths_runtime(lock_path, sizeof(lock_path), CLI_LOCK_NAME))
		return (CLI_FAILED);
	/* 2. one `open` at a time: two quick Enters make one window. The
	**    lock goes when this process ends */
	lock_fd = open(lock_path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
	if (lock_fd >= 0)
		flock(lock_fd, LOCK_EX);
	/* 3. the queue, on disk */
	if (cli_queue_write(count, paths, &start) <= 0)
	{
		cli_say("no audio files there");
		return (CLI_FAILED);
	}
	/* 4. a player that is open takes it and comes to the front */
	if (ipc_open(&ipc, socket_path, 0))
	{
		is_taken = cli_queue_send(&ipc, start, true);
		ipc_close(&ipc);
		if (!is_taken)
		{
			cli_say("the player did not take the files");
			return (CLI_FAILED);
		}
		de_sway_raise(WINDOW_APP_ID);
		return (CLI_OK);
	}
	/* 5. else a new window, which loads the queue itself; wait until
	**    its mpv listens, so the next `open` finds it */
	window = window_open(start);
	if (window < 0)
	{
		cli_say("no terminal to open a window with: install ghostty "
			"or foot");
		return (CLI_FAILED);
	}
	if (window > 0 && !ipc_open(&ipc, socket_path, WINDOW_START_MS))
	{
		cli_say("the player's window did not start");
		return (CLI_FAILED);
	}
	if (window > 0)
		ipc_close(&ipc);
	return (CLI_OK);
}
