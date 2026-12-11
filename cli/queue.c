/* cli/queue.c: the paths on the command line, written as the queue
** file mpv loads. cli/CONTRACT.md */
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "cli/cli.h"
#include "core/mpv/mpv.h"
#include "core/queue/queue.h"
#include "core/text/text.h"
#include "sys/files/files.h"
#include "sys/paths/paths.h"

/* room for QUEUE_CAP paths of any length a file can have */
#define LIST_CAP ((size_t)QUEUE_CAP * (PATH_MAX + NAME_MAX + 2))

/* how long mpv gets to answer a load: 50 waits of 100 ms */
#define ANSWER_WAIT_MS 100
#define ANSWER_WAITS 50

_Static_assert(FILES_LIST_CAP <= QUEUE_INPUT_CAP,
	"a folder listing must fit core/queue's input");

typedef struct s_fill
{
	t_text		list;
	int32_t		count;
	int32_t		start;
	uint32_t	dropped;
}	t_fill;

static void	add_folder(t_fill *fill, const char *dir, const char *chosen);
static void	add_path(t_fill *fill, const char *path, bool is_alone);

int32_t	cli_queue_write(int count, char **paths, int32_t *start)
{
	char	queue_path[PATH_MAX];
	char	*bytes;
	t_fill	fill;
	int		i;

	bytes = malloc(LIST_CAP);
	if (bytes == NULL
		|| !paths_runtime(queue_path, sizeof(queue_path), CLI_QUEUE_NAME))
	{
		free(bytes);
		return (-1);
	}
	memset(&fill, 0, sizeof(fill));
	fill.list = text_init(bytes, LIST_CAP);
	/* 1. each path in turn; one file alone brings its folder along */
	for (i = 0; i < count; i++)
		add_path(&fill, paths[i], count == 1);
	if (fill.dropped > 0)
		cli_say("the queue is full: %u tracks left out", fill.dropped);
	/* 2. on disk, for mpv to load */
	if (fill.count > 0 && !files_write(queue_path, bytes, fill.list.len))
		fill.count = -1;
	free(bytes);
	*start = fill.start;
	return (fill.count);
}

/* is_leaving: the caller closes the socket next */
bool	cli_queue_send(t_ipc *ipc, int32_t start, bool is_leaving)
{
	char	queue_path[PATH_MAX];
	char	buf[PATH_MAX * 2 + 256];
	t_text	asks;
	int32_t	due;

	/* 1. the lines that load the queue */
	if (!paths_runtime(queue_path, sizeof(queue_path), CLI_QUEUE_NAME))
		return (false);
	asks = text_init(buf, sizeof(buf));
	mpv_ask_load(&asks, queue_path, start);
	if (!ipc_send(ipc, asks.data, asks.len))
		return (false);
	if (!is_leaving)
		return (true);
	/* 2. before the socket closes, mpv's answer to every line: it stops
	**    reading a client it can't answer, and the lines it had not run
	**    yet are lost (closed before the first answer: 200 times of
	**    200) */
	char	*line;
	size_t	i;
	int32_t	waits;

	due = 0;
	for (i = 0; i < asks.len; i++)
	{
		if (asks.data[i] == '\n')
			due++;
	}
	for (waits = 0; due > 0 && waits < ANSWER_WAITS; waits++)
	{
		line = ipc_take_line(ipc);
		while (line != NULL)
		{
			/* an answer has this key; an event never does */
			if (strstr(line, "\"error\":") != NULL)
				due--;
			line = ipc_take_line(ipc);
		}
		if (due > 0)
			ipc_wait(ipc, ANSWER_WAIT_MS);
	}
	return (due <= 0);
}

/* a folder gives its audio files; a file gives itself, or, when it is
** the only path, its whole folder starting at it */
static void	add_path(t_fill *fill, const char *path, bool is_alone)
{
	char	real[PATH_MAX];
	char	*slash;

	if (!files_resolve(path, real, sizeof(real)))
	{
		cli_say("no such file: %s", path);
		return ;
	}
	if (files_is_dir(real))
	{
		add_folder(fill, real, NULL);
		return ;
	}
	slash = strrchr(real, '/');
	if (is_alone && slash != NULL && slash != real)
	{
		*slash = '\0';
		add_folder(fill, real, slash + 1);
		return ;
	}
	if (fill->count == QUEUE_CAP)
	{
		fill->dropped++;
		return ;
	}
	text_putf(&fill->list, "%s\n", real);
	fill->count++;
}

static void	add_folder(t_fill *fill, const char *dir, const char *chosen)
{
	t_queue			queue;
	t_files_list	files;
	t_queue_in		in;
	uint32_t		i;

	if (!files_list(&files, dir))
	{
		cli_say("can't read the folder: %s", dir);
		return ;
	}
	in.names = files.name;
	in.count = files.count;
	in.chosen = chosen;
	queue_build(&queue, &in);
	if (chosen != NULL)
		fill->start = fill->count + (int32_t)queue.start;
	fill->dropped += queue.dropped + files.dropped;
	for (i = 0; i < queue.count; i++)
	{
		if (fill->count == QUEUE_CAP)
			fill->dropped++;
		else
		{
			text_putf(&fill->list, "%s/%s\n", dir, queue.name[i]);
			fill->count++;
		}
	}
	files_list_free(&files);
}
