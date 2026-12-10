/* sys/de_sway/de_sway.c: what only sway can do for the player.
** sys/de_sway/CONTRACT.md */
#include <stdio.h>
#include <stdlib.h>
#include "sys/de_sway/de_sway.h"
#include "sys/exec/exec.h"

void	de_sway_raise(const char *app_id)
{
	char		rule[256];
	const char	*socket_path;
	t_exec_job	job;

	socket_path = getenv("SWAYSOCK");
	if (socket_path == NULL || socket_path[0] == '\0'
		|| !exec_has("swaymsg"))
		return ;
	snprintf(rule, sizeof(rule), "[app_id=\"^%s$\"] move container to "
		"workspace current, focus", app_id);
	char *const	argv[] = {"swaymsg", "-q", rule, NULL};

	job = (t_exec_job){.argv = argv, .stdin_fd = -1, .stdout_fd = -1};
	exec_wait(exec_start(&job));
}
