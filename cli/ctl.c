/* cli/ctl.c: `wamp ctl`: one word to the player that is open.
** cli/CONTRACT.md */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cli/cli.h"
#include "core/draw/draw.h"
#include "core/mpv/mpv.h"
#include "core/text/text.h"
#include "sys/paths/paths.h"

/* how long mpv gets to answer */
#define ANSWER_MS 1000

typedef struct s_word
{
	const char	*word;
	t_mpv_ask	ask;
	bool		takes_number;
}	t_word;

/* the words of `ctl` and what each asks of mpv */
static const t_word	WORDS[] = {
{"toggle", MPV_ASK_TOGGLE, false},
{"play", MPV_ASK_PLAY, false},
{"pause", MPV_ASK_PAUSE, false},
{"next", MPV_ASK_NEXT, false},
{"prev", MPV_ASK_PREV, false},
{"stop", MPV_ASK_STOP, false},
{"quit", MPV_ASK_QUIT, false},
{"mute", MPV_ASK_MUTE, false},
{"shuffle", MPV_ASK_SHUFFLE, false},
{"seek", MPV_ASK_SEEK, true},
{"seekpct", MPV_ASK_SEEK_PERCENT, true},
{"vol", MPV_ASK_VOLUME_ADD, true},
};

static int	say_status(t_ipc *ipc, bool as_json);
static bool	read_until(t_ipc *ipc, t_mpv *mpv, bool for_pos);

int	cli_ctl(int count, char **words)
{
	char			socket_path[PATH_MAX];
	char			buf[256];
	char			*end;
	t_ipc			ipc;
	t_text			asks;
	const t_word	*word;
	double			number;
	size_t			i;
	int				code;

	/* 1. which word */
	word = NULL;
	for (i = 0; count >= 1 && i < sizeof(WORDS) / sizeof(WORDS[0]); i++)
	{
		if (strcmp(words[0], WORDS[i].word) == 0)
			word = &WORDS[i];
	}
	number = 0;
	end = "";
	if (word != NULL && word->takes_number && count >= 2)
		number = strtod(words[1], &end);
	if ((word == NULL && (count < 1 || strcmp(words[0], "status") != 0))
		|| (word != NULL && word->takes_number
			&& (count < 2 || words[1][0] == '\0' || *end != '\0')))
	{
		cli_say("ctl: toggle play pause next prev stop quit mute shuffle, "
			"seek N, seekpct N, vol N, status [--json]");
		return (CLI_USAGE);
	}
	/* 2. the player that is open */
	if (!paths_runtime(socket_path, sizeof(socket_path), CLI_SOCKET_NAME)
		|| !ipc_open(&ipc, socket_path, 0))
	{
		cli_say("no player is open");
		return (CLI_FAILED);
	}
	/* 3. say it, and hear mpv take it before leaving */
	code = CLI_OK;
	if (word == NULL)
		code = say_status(&ipc, count >= 2
				&& strcmp(words[1], "--json") == 0);
	else
	{
		asks = text_init(buf, sizeof(buf));
		mpv_ask(&asks, word->ask, number);
		if (!ipc_send(&ipc, asks.data, asks.len))
			code = CLI_FAILED;
		ipc_wait(&ipc, ANSWER_MS);
	}
	ipc_close(&ipc);
	return (code);
}

static int	say_status(t_ipc *ipc, bool as_json)
{
	char	buf[MPV_PATH_CAP * 8];
	t_mpv	*mpv;
	t_text	out;
	bool	is_known;

	mpv = malloc(sizeof(*mpv));
	if (mpv == NULL)
		return (CLI_FAILED);
	mpv_init(mpv);
	/* 1. everything mpv knows, then where in the track it is */
	out = text_init(buf, sizeof(buf));
	mpv_ask_observe(&out);
	is_known = ipc_send(ipc, out.data, out.len)
		&& read_until(ipc, mpv, false);
	out = text_init(buf, sizeof(buf));
	mpv_ask(&out, MPV_ASK_POS, 0);
	is_known = is_known && ipc_send(ipc, out.data, out.len)
		&& read_until(ipc, mpv, true);
	/* 2. one line on stdout */
	out = text_init(buf, sizeof(buf));
	draw_status(&out, mpv, as_json);
	if (is_known)
		fputs(buf, stdout);
	else
		cli_say("the player did not answer");
	free(mpv);
	if (!is_known)
		return (CLI_FAILED);
	return (CLI_OK);
}

/* applies mpv's lines until it has reported everything (or, for_pos,
** answered MPV_ASK_POS). False when it took longer than ANSWER_MS */
static bool	read_until(t_ipc *ipc, t_mpv *mpv, bool for_pos)
{
	char	*line;
	bool	is_done;
	int		waits;

	is_done = false;
	for (waits = 0; !is_done && waits < 50; waits++)
	{
		line = ipc_take_line(ipc);
		while (line != NULL)
		{
			mpv_apply(mpv, line);
			if (for_pos && strstr(line, "\"request_id\":1") != NULL)
				is_done = true;
			line = ipc_take_line(ipc);
		}
		if (!for_pos && mpv_is_synced(mpv))
			is_done = true;
		if (!is_done)
			ipc_wait(ipc, ANSWER_MS / 50);
	}
	return (is_done);
}
