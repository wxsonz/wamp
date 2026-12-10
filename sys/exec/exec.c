/* sys/exec/exec.c: the one place a program is started, so a test can
** record the calls instead of making them. sys/exec/CONTRACT.md */
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "sys/exec/exec.h"

static void	record_call(const char *file, char *const *argv);

pid_t	exec_start(const t_exec_job *job)
{
	const char	*record;
	pid_t		pid;

	/* 1. under a test: write the call down instead of making it */
	record = getenv("WAMP_RECORD");
	if (record != NULL && record[0] != '\0')
	{
		record_call(record, job->argv);
		return (0);
	}
	/* 2. the parent goes on with the child's pid (or -1) */
	pid = fork();
	if (pid != 0)
		return (pid);
	/* 3. the child: nothing of ours but the fds it was given. The
	**    player blocks its signals (it reads them from a signalfd): a
	**    child would inherit that and never see SIGTERM */
	sigset_t	none;
	int			null_fd;

	sigemptyset(&none);
	sigprocmask(SIG_SETMASK, &none, NULL);
	if (job->is_detached)
		setsid();
	if (job->dies_with_parent)
		prctl(PR_SET_PDEATHSIG, SIGTERM);
	null_fd = open("/dev/null", O_RDWR);
	if (job->stdin_fd >= 0)
		dup2(job->stdin_fd, 0);
	else
		dup2(null_fd, 0);
	if (job->stdout_fd >= 0)
		dup2(job->stdout_fd, 1);
	else
		dup2(null_fd, 1);
	dup2(null_fd, 2);
	execvp(job->argv[0], job->argv);
	_exit(127);
}

int	exec_wait(pid_t pid)
{
	int	status;

	if (pid <= 0)
		return (-1);
	while (waitpid(pid, &status, 0) < 0)
	{
		/* interrupted: wait again; anything else: it isn't ours */
		if (kill(pid, 0) != 0)
			return (-1);
	}
	if (!WIFEXITED(status))
		return (-1);
	return (WEXITSTATUS(status));
}

void	exec_stop(pid_t pid)
{
	if (pid <= 0)
		return ;
	kill(pid, SIGTERM);
	exec_wait(pid);
}

bool	exec_has(const char *program)
{
	char		candidate[PATH_MAX];
	const char	*path;
	size_t		len;

	path = getenv("PATH");
	while (path != NULL && *path != '\0')
	{
		len = strcspn(path, ":");
		snprintf(candidate, sizeof(candidate), "%.*s/%s", (int)len, path,
			program);
		if (len > 0 && access(candidate, X_OK) == 0)
			return (true);
		path += len;
		if (*path == ':')
			path++;
	}
	return (false);
}

/* one line per call: the arguments, a tab between them */
static void	record_call(const char *file, char *const *argv)
{
	FILE	*out;
	size_t	i;

	out = fopen(file, "a");
	if (out == NULL)
		return ;
	for (i = 0; argv[i] != NULL; i++)
	{
		if (i > 0)
			fputc('\t', out);
		fputs(argv[i], out);
	}
	fputc('\n', out);
	fclose(out);
}
