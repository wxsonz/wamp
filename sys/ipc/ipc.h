/* sys/ipc/ipc.h: the socket mpv listens on, read line by line.
** sys/ipc/CONTRACT.md */
#ifndef IPC_H
# define IPC_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>

/* the longest line kept: mpv's playlist of QUEUE_CAP long paths fits */
# define IPC_LINE_CAP 4194304

typedef struct s_ipc
{
	int			fd;
	char		*data;
	size_t		len;
	size_t		start;
	bool		is_skipping;
	uint32_t	dropped;
}	t_ipc;

bool	ipc_open(t_ipc *ipc, const char *socket_path, int32_t wait_ms);
void	ipc_close(t_ipc *ipc);
bool	ipc_send(t_ipc *ipc, const char *bytes, size_t n);
bool	ipc_fill(t_ipc *ipc);
bool	ipc_wait(t_ipc *ipc, int32_t wait_ms);
char	*ipc_take_line(t_ipc *ipc);

#endif
