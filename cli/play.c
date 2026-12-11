/* cli/play.c: the player in this terminal: mpv started, then one loop
** that reads keys and mpv and redraws. cli/CONTRACT.md */
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <time.h>
#include <unistd.h>
#include "cli/cli.h"
#include "core/draw/draw.h"
#include "core/keys/keys.h"
#include "core/layout/layout.h"
#include "core/mpv/mpv.h"
#include "core/text/text.h"
#include "core/ui/ui.h"
#include "sys/art/art.h"
#include "sys/exec/exec.h"
#include "sys/files/files.h"
#include "sys/paths/paths.h"
#include "sys/term/term.h"

/* one screen of text with its colours: 400x150 cells fit with room */
#define FRAME_CAP 1048576
/* every event of one read asking two things of mpv */
#define ASKS_CAP 65536
/* how often the place in the track is asked for, and the longest the
** loop sleeps */
#define TICK_MS 200
#define MPV_START_MS 5000
#define VOLUME_DEFAULT_PCT 50
#define VOLUME_MAX_PCT 130

/* begin, end: the terminal shows the frame whole, never half-drawn */
#define SYNC_BEGIN "\033[?2026h"
#define SYNC_END "\033[?2026l"
#define CLEAR "\033[2J"

typedef struct s_play
{
	t_term		term;
	t_ipc		ipc;
	t_art		art;
	t_keys		keys;
	t_ui		ui;
	t_layout	layout;
	t_mpv		*mpv;
	char		*frame;
	char		*shown;
	t_keys_out	*events;
	size_t		shown_len;
	pid_t		mpv_pid;
	int			signal_fd;
	uint64_t	asked_pos_ms;
}	t_play;

static int		run(int32_t start);
static bool		play_start(t_play *play, int32_t start);
static bool		play_step(t_play *play);
static void		play_stop(t_play *play);
static bool		take_keys(t_play *play, t_text *asks);
static bool		take_mpv(t_play *play);
static void		show(t_play *play);
static pid_t	start_mpv(const char *socket_path);
static uint64_t	now_ms(void);

int	cli_play(int count, char **paths)
{
	int32_t	start;

	if (count == 0)
	{
		cli_say("nothing to play: give it a file or a folder (--help)");
		return (CLI_USAGE);
	}
	if (!cli_has_mpv())
		return (CLI_FAILED);
	if (cli_queue_write(count, paths, &start) <= 0)
	{
		cli_say("no audio files there");
		return (CLI_FAILED);
	}
	return (run(start));
}

/* the queue file is already written: by `open`, for its new window */
int	cli_resume(int count, char **words)
{
	int32_t	start;

	start = 0;
	if (count >= 1)
		start = (int32_t)strtol(words[0], NULL, 10);
	return (run(start));
}

static int	run(int32_t start)
{
	t_play	play;

	/* 1. what must be there */
	if (!cli_has_mpv())
		return (CLI_FAILED);
	if (!isatty(0) || !isatty(1))
	{
		cli_say("this needs a terminal; from a script use: "
			"wamp open FILE");
		return (CLI_FAILED);
	}
	/* 2. mpv playing the queue, then the terminal */
	if (!play_start(&play, start))
	{
		cli_say("mpv did not start");
		play_stop(&play);
		return (CLI_FAILED);
	}
	term_open(&play.term);
	art_open(&play.art);
	/* 3. the loop, until a quit, a closed window or mpv going away */
	while (play_step(&play))
		;
	play_stop(&play);
	return (CLI_OK);
}

static bool	play_start(t_play *play, int32_t start)
{
	char		socket_path[PATH_MAX];
	char		buf[4096];
	sigset_t	signals;
	t_text		asks;

	memset(play, 0, sizeof(*play));
	play->ipc.fd = -1;
	play->art.fd = -1;
	play->mpv = malloc(sizeof(*play->mpv));
	play->frame = malloc(FRAME_CAP);
	play->shown = malloc(FRAME_CAP);
	play->events = malloc(sizeof(*play->events));
	/* 1. signals come in through a fd, like everything else the loop
	**    waits for */
	sigemptyset(&signals);
	sigaddset(&signals, SIGWINCH);
	sigaddset(&signals, SIGTERM);
	sigaddset(&signals, SIGHUP);
	sigaddset(&signals, SIGINT);
	sigprocmask(SIG_BLOCK, &signals, NULL);
	play->signal_fd = signalfd(-1, &signals, SFD_CLOEXEC | SFD_NONBLOCK);
	if (play->mpv == NULL || play->frame == NULL || play->shown == NULL
		|| play->events == NULL || play->signal_fd < 0
		|| !paths_runtime(socket_path, sizeof(socket_path), CLI_SOCKET_NAME))
		return (false);
	mpv_init(play->mpv);
	ui_init(&play->ui);
	/* 2. the mpv of a player that is open, or one of our own */
	if (!ipc_open(&play->ipc, socket_path, 0))
	{
		play->mpv_pid = start_mpv(socket_path);
		if (play->mpv_pid <= 0
			|| !ipc_open(&play->ipc, socket_path, MPV_START_MS))
			return (false);
	}
	/* 3. it reports everything from now on, and plays the queue */
	asks = text_init(buf, sizeof(buf));
	mpv_ask_observe(&asks);
	return (ipc_send(&play->ipc, asks.data, asks.len)
		&& cli_queue_send(&play->ipc, start, false));
}

static bool	play_step(t_play *play)
{
	char					buf[ASKS_CAP];
	struct pollfd			fds[4];
	struct signalfd_siginfo	info;
	t_ui_view				view;
	t_text					asks;
	bool					goes_on;

	/* 1. sleep until a key, mpv, a signal, the picture or the tick */
	fds[0] = (struct pollfd){0, POLLIN, 0};
	fds[1] = (struct pollfd){play->ipc.fd, POLLIN, 0};
	fds[2] = (struct pollfd){play->signal_fd, POLLIN, 0};
	fds[3] = (struct pollfd){play->art.fd, POLLIN, 0};
	poll(fds, 4, TICK_MS);
	/* 2. signals: a new size is seen by the redraw; the rest mean go */
	goes_on = true;
	while (read(play->signal_fd, &info, sizeof(info)) == sizeof(info))
	{
		if (info.ssi_signo != SIGWINCH)
			goes_on = false;
	}
	/* 3. keys and mouse become asks; mpv's lines become state */
	asks = text_init(buf, sizeof(buf));
	if (fds[0].revents != 0 && !take_keys(play, &asks))
		goes_on = false;
	if (fds[1].revents != 0 && !take_mpv(play))
		goes_on = false;
	if (fds[3].revents != 0)
		art_read(&play->art);
	/* 4. follow what mpv did, and ask where in the track it is */
	view = (t_ui_view){play->mpv, &play->layout, now_ms()};
	ui_sync(&play->ui, &view);
	if (!play->mpv->is_idle && view.now_ms - play->asked_pos_ms >= TICK_MS)
	{
		mpv_ask(&asks, MPV_ASK_POS, 0);
		play->asked_pos_ms = view.now_ms;
	}
	if (asks.len > 0 && !ipc_send(&play->ipc, asks.data, asks.len))
		goes_on = false;
	/* 5. the screen */
	if (goes_on && !play->ui.wants_quit && !play->mpv->is_gone)
		show(play);
	return (goes_on && !play->ui.wants_quit && !play->mpv->is_gone);
}

/* false when the terminal is gone */
static bool	take_keys(t_play *play, t_text *asks)
{
	char		bytes[KEYS_INPUT_CAP];
	t_ui_view	view;
	ssize_t		got;
	size_t		i;

	got = read(0, bytes, sizeof(bytes));
	if (got <= 0)
		return (false);
	keys_parse(&play->keys, bytes, (size_t)got, play->events);
	view = (t_ui_view){play->mpv, &play->layout, now_ms()};
	for (i = 0; i < play->events->count; i++)
		ui_event(&play->ui, &view, &play->events->event[i], asks);
	return (true);
}

/* false when mpv closed its socket */
static bool	take_mpv(t_play *play)
{
	char	*line;

	if (!ipc_fill(&play->ipc))
		return (false);
	line = ipc_take_line(&play->ipc);
	while (line != NULL)
	{
		mpv_apply(play->mpv, line);
		line = ipc_take_line(&play->ipc);
	}
	return (true);
}

static void	show(t_play *play)
{
	t_term_size	size;
	t_layout_in	place;
	t_layout	next;
	t_draw_in	in;
	t_text		out;
	char		*swap;

	/* 1. where everything goes in the window as it is now */
	term_read_size(&size);
	place = (t_layout_in){size.cols, size.rows, size.cell_w_px,
		size.cell_h_px, play->art.kind != COVER_OFF, play->ui.shows_help,
		play->mpv->queue_count > 1, play->mpv->duration_s};
	layout_place(&next, &place);
	/* 2. a new layout: what is on screen, picture included, is stale */
	if (memcmp(&next, &play->layout, sizeof(next)) != 0)
	{
		play->layout = next;
		play->shown_len = 0;
		term_write(CLEAR, strlen(CLEAR));
		art_drop(&play->art);
	}
	/* 3. the picture for this track in this box (none: takes it away) */
	if (play->mpv->is_idle)
		art_want(&play->art, "", &play->layout);
	else
		art_want(&play->art, play->mpv->path, &play->layout);
	/* 4. the frame; written only when it differs from the one showing */
	in = (t_draw_in){play->mpv, &play->ui, &play->layout, now_ms(),
		play->art.is_shown};
	out = text_init(play->frame, FRAME_CAP);
	draw_frame(&out, &in);
	if (out.len != play->shown_len
		|| memcmp(play->frame, play->shown, out.len) != 0)
	{
		term_write(SYNC_BEGIN, strlen(SYNC_BEGIN));
		term_write(out.data, out.len);
		term_write(SYNC_END, strlen(SYNC_END));
		swap = play->shown;
		play->shown = play->frame;
		play->frame = swap;
		play->shown_len = out.len;
	}
	/* 5. a picture that just became ready goes over its box */
	art_show(&play->art);
}

static void	play_stop(t_play *play)
{
	char	path[PATH_MAX];
	char	buf[256];
	t_text	out;

	/* 1. the volume is kept for next time */
	if (play->mpv != NULL && mpv_is_synced(play->mpv)
		&& paths_state(path, sizeof(path), CLI_VOLUME_NAME))
	{
		out = text_init(buf, sizeof(buf));
		text_putf(&out, "%d\n", play->mpv->volume_pct);
		files_write(path, out.data, out.len);
	}
	/* 2. the music ends with the player */
	if (play->ipc.fd >= 0)
	{
		out = text_init(buf, sizeof(buf));
		mpv_ask(&out, MPV_ASK_QUIT, 0);
		ipc_send(&play->ipc, out.data, out.len);
	}
	exec_stop(play->mpv_pid);
	/* 3. the terminal as it was */
	if (play->term.is_open)
		art_want(&play->art, "", &play->layout);
	art_close(&play->art);
	term_close(&play->term);
	if (play->ipc.fd >= 0)
		ipc_close(&play->ipc);
	if (play->signal_fd >= 0)
		close(play->signal_fd);
	free(play->mpv);
	free(play->frame);
	free(play->shown);
	free(play->events);
}

/* mpv with nothing of the user's mpv setup in it: no window, no keys,
** no scripts; it only plays and listens on the socket. It dies with
** us, however we die: no player, no music */
static pid_t	start_mpv(const char *socket_path)
{
	char		saved[32];
	char		volume[32];
	char		server[PATH_MAX + 32];
	char		state_path[PATH_MAX];
	long		volume_pct;
	t_exec_job	job;

	volume_pct = VOLUME_DEFAULT_PCT;
	if (paths_state(state_path, sizeof(state_path), CLI_VOLUME_NAME)
		&& files_read(state_path, saved, sizeof(saved))
		&& saved[0] >= '0' && saved[0] <= '9')
		volume_pct = strtol(saved, NULL, 10);
	if (volume_pct > VOLUME_MAX_PCT)
		volume_pct = VOLUME_MAX_PCT;
	snprintf(volume, sizeof(volume), "--volume=%ld", volume_pct);
	snprintf(server, sizeof(server), "--input-ipc-server=%s", socket_path);
	char *const	argv[] = {"mpv", "--no-config", "--idle=yes", "--no-video",
		"--audio-display=no", "--no-terminal", "--keep-open=yes",
		"--audio-client-name=wamp", "--volume-max=130", volume,
		server, NULL};

	job = (t_exec_job){.argv = argv, .stdin_fd = -1, .stdout_fd = -1,
		.dies_with_parent = true};
	return (exec_start(&job));
}

static uint64_t	now_ms(void)
{
	struct timespec	now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return ((uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000);
}
