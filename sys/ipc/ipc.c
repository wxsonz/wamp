/* sys/ipc/ipc.c: the socket mpv listens on, read line by line.
** sys/ipc/CONTRACT.md */
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "sys/ipc/ipc.h"

#define RETRY_MS 20

static int	connect_once(const char *socket_path);

bool	ipc_open(t_ipc *ipc, const char *socket_path, int32_t wait_ms)
{
	struct timespec	pause;
	int32_t			waited_ms;

	memset(ipc, 0, sizeof(*ipc));
	pause.tv_sec = 0;
	pause.tv_nsec = RETRY_MS * 1000000L;
	/* 1. connect, trying again while the listener is still starting */
	ipc->fd = connect_once(socket_path);
	for (waited_ms = 0; ipc->fd < 0 && waited_ms < wait_ms;
		waited_ms += RETRY_MS)
	{
		nanosleep(&pause, NULL);
		ipc->fd = connect_once(socket_path);
	}
	if (ipc->fd < 0)
		return (false);
	/* 2. room for the longest line */
	ipc->data = malloc(IPC_LINE_CAP);
	if (ipc->data == NULL)
	{
		close(ipc->fd);
		ipc->fd = -1;
		return (false);
	}
	return (true);
}

void	ipc_close(t_ipc *ipc)
{
	if (ipc->fd >= 0)
		close(ipc->fd);
	free(ipc->data);
	ipc->fd = -1;
	ipc->data = NULL;
	ipc->len = 0;
	ipc->start = 0;
}

bool	ipc_send(t_ipc *ipc, const char *bytes, size_t n)
{
	ssize_t	sent;

	while (n > 0)
	{
		sent = send(ipc->fd, bytes, n, MSG_NOSIGNAL);
		if (sent < 0 && errno != EINTR)
			return (false);
		if (sent > 0)
		{
			bytes += sent;
			n -= (size_t)sent;
		}
	}
	return (true);
}

bool	ipc_fill(t_ipc *ipc)
{
	ssize_t	got;
	char	*end;

	/* 1. lines already handed out make room at the front */
	memmove(ipc->data, ipc->data + ipc->start, ipc->len - ipc->start);
	ipc->len -= ipc->start;
	ipc->start = 0;
	/* 2. a line longer than the buffer: drop it, count it, and skip
	**    what is still to come of it */
	if (ipc->len == IPC_LINE_CAP - 1)
	{
		ipc->len = 0;
		ipc->is_skipping = true;
		ipc->dropped++;
	}
	/* 3. read what is there */
	got = recv(ipc->fd, ipc->data + ipc->len, IPC_LINE_CAP - 1 - ipc->len,
			MSG_DONTWAIT);
	if (got == 0)
		return (false);
	if (got < 0)
		return (errno == EAGAIN || errno == EINTR);
	ipc->len += (size_t)got;
	/* 4. still inside the dropped line: keep only what follows its end */
	if (ipc->is_skipping)
	{
		end = memchr(ipc->data, '\n', ipc->len);
		if (end == NULL)
			ipc->len = 0;
		else
		{
			ipc->len -= (size_t)(end + 1 - ipc->data);
			memmove(ipc->data, end + 1, ipc->len);
			ipc->is_skipping = false;
		}
	}
	return (true);
}

bool	ipc_wait(t_ipc *ipc, int32_t wait_ms)
{
	struct pollfd	fd;

	fd.fd = ipc->fd;
	fd.events = POLLIN;
	fd.revents = 0;
	if (poll(&fd, 1, wait_ms) <= 0)
		return (false);
	return (ipc_fill(ipc));
}

char	*ipc_take_line(t_ipc *ipc)
{
	char	*line;
	char	*end;

	line = ipc->data + ipc->start;
	end = memchr(line, '\n', ipc->len - ipc->start);
	if (end == NULL)
		return (NULL);
	*end = '\0';
	ipc->start = (size_t)(end + 1 - ipc->data);
	return (line);
}

static int	connect_once(const char *socket_path)
{
	struct sockaddr_un	address;
	int					fd;

	if (strlen(socket_path) >= sizeof(address.sun_path))
		return (-1);
	fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return (-1);
	memset(&address, 0, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, socket_path);
	if (connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0)
	{
		close(fd);
		return (-1);
	}
	return (fd);
}
