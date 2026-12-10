/* sys/window/window.c: the pop-up terminal window the player runs in.
** sys/window/CONTRACT.md */
#include <limits.h>
#include <stdio.h>
#include <unistd.h>
#include "sys/exec/exec.h"
#include "sys/window/window.h"

pid_t	window_open(int32_t start)
{
	char		self[PATH_MAX];
	char		index[16];
	ssize_t		len;
	t_exec_job	job;

	/* 1. this program, by its real path: the window may get no PATH */
	len = readlink("/proc/self/exe", self, sizeof(self) - 1);
	if (len <= 0)
		return (-1);
	self[len] = '\0';
	snprintf(index, sizeof(index), "%d", start);
	job = (t_exec_job){.stdin_fd = -1, .stdout_fd = -1,
		.is_detached = true};
	/* 2. ghostty: its own process, so the window has its own app id
	**    from the first moment (a window of the shared instance can
	**    only be told apart by its title, after it opened) */
	char *const	ghostty[] = {"ghostty", "--gtk-single-instance=false",
		"--class=" WINDOW_APP_ID, "--window-width=92",
		"--window-height=22", "--confirm-close-surface=false", "-e", self,
		"resume", index, NULL};
	char *const	foot[] = {"foot", "-a", WINDOW_APP_ID, "-T", "wamp",
		"-W", "92x22", "-e", self, "resume", index, NULL};

	if (exec_has("ghostty"))
		job.argv = ghostty;
	else if (exec_has("foot"))
		job.argv = foot;
	else
		return (-1);
	return (exec_start(&job));
}
