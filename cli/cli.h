/* cli/cli.h: the command's parts, for main.c to wire.
** cli/CONTRACT.md */
#ifndef CLI_H
# define CLI_H

# include <stdbool.h>
# include <stdint.h>
# include "sys/ipc/ipc.h"

/* the player's files: the first three under paths_runtime, the last
** under paths_state */
# define CLI_SOCKET_NAME "mpv.sock"
# define CLI_QUEUE_NAME "queue.m3u"
# define CLI_LOCK_NAME "lock"
# define CLI_VOLUME_NAME "volume"

typedef enum e_cli_exit
{
	CLI_OK,
	CLI_FAILED,
	CLI_USAGE,
	CLI_EXIT_COUNT
}	t_cli_exit;

int		cli_play(int count, char **paths);
int		cli_resume(int count, char **words);
int		cli_open(int count, char **paths);
int		cli_ctl(int count, char **words);
int		cli_audio(int count, char **names);
int32_t	cli_queue_write(int count, char **paths, int32_t *start);
bool	cli_queue_send(t_ipc *ipc, int32_t start, bool is_leaving);
bool	cli_has_mpv(void);
void	cli_say(const char *fmt, ...)
		__attribute__((format(printf, 1, 2)));

#endif
