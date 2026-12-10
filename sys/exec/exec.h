/* sys/exec/exec.h: the one place a program is started.
** sys/exec/CONTRACT.md */
#ifndef EXEC_H
# define EXEC_H

# include <stdbool.h>
# include <sys/types.h>

/* stdin_fd, stdout_fd: -1 for /dev/null. stderr is always /dev/null */
typedef struct s_exec_job
{
	char *const	*argv;
	int			stdin_fd;
	int			stdout_fd;
	bool		is_detached;
	bool		dies_with_parent;
}	t_exec_job;

pid_t	exec_start(const t_exec_job *job);
int		exec_wait(pid_t pid);
void	exec_stop(pid_t pid);
bool	exec_has(const char *program);

#endif
