/* sys/art/art.c: the cover picture: found beside or inside the track,
** rendered by chafa in the background, shown when ready.
** sys/art/CONTRACT.md */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "core/cover/cover.h"
#include "core/text/text.h"
#include "sys/art/art.h"
#include "sys/exec/exec.h"
#include "sys/files/files.h"
#include "sys/term/term.h"

/* chafa --help is about 10 KiB */
#define HELP_CAP 32768
/* cover_put adds cursor moves and blanks around the picture */
#define PLACED_EXTRA 65536

static t_cover_kind	detect_kind(void);
static bool			tmux_passes_kitty(void);
static bool			chafa_has_probe(void);
static void			read_output(char *const *argv, char *out, size_t cap);
static void			start(t_art *art);
static void			start_job(t_art *art, const char *picture);
static void			cancel(t_art *art);
static void			hide(t_art *art);
static bool			find_picture(t_art *art, t_cover_pass pass, char *out);

void	art_open(t_art *art)
{
	memset(art, 0, sizeof(*art));
	art->fd = -1;
	art->kind = detect_kind();
	if (art->kind == COVER_OFF)
		return ;
	art->has_probe = chafa_has_probe();
	art->data = malloc(ART_DATA_CAP);
	art->placed = malloc(ART_DATA_CAP + PLACED_EXTRA);
	/* no memory for pictures: the player goes on without them */
	if (art->data == NULL || art->placed == NULL)
	{
		art_close(art);
		art->kind = COVER_OFF;
	}
}

void	art_close(t_art *art)
{
	cancel(art);
	free(art->data);
	free(art->placed);
	art->data = NULL;
	art->placed = NULL;
}

void	art_want(t_art *art, const char *path, const t_layout *layout)
{
	t_box	box;

	box = layout->cover;
	/* 1. no picture wanted, or none possible */
	if (art->kind == COVER_OFF || box.w == 0 || path[0] == '\0')
	{
		cancel(art);
		hide(art);
		art->path[0] = '\0';
		art->stage = ART_IDLE;
		return ;
	}
	/* 2. the one already on its way or on screen */
	if (art->stage != ART_IDLE && strcmp(art->path, path) == 0
		&& memcmp(&art->box, &box, sizeof(box)) == 0)
		return ;
	/* 3. another track or another box: start over */
	cancel(art);
	hide(art);
	snprintf(art->path, sizeof(art->path), "%s", path);
	art->box = box;
	art->cell_ratio_pct = layout->cell_ratio_pct;
	start(art);
}

void	art_read(t_art *art)
{
	ssize_t	got;
	int		chafa_code;

	if (art->fd < 0)
		return ;
	/* 1. more of the picture; one too big for the buffer is given up */
	got = read(art->fd, art->data + art->len, ART_DATA_CAP - 1 - art->len);
	if (got > 0)
	{
		art->len += (size_t)got;
		if (art->len == ART_DATA_CAP - 1)
		{
			art->dropped++;
			cancel(art);
			art->stage = ART_NONE;
		}
		return ;
	}
	if (got < 0 && (errno == EAGAIN || errno == EINTR))
		return ;
	/* 2. the end: was it a picture? */
	close(art->fd);
	art->fd = -1;
	chafa_code = exec_wait(art->chafa_pid);
	exec_wait(art->ffmpeg_pid);
	art->chafa_pid = 0;
	art->ffmpeg_pid = 0;
	art->data[art->len] = '\0';
	if (chafa_code == 0 && art->len > 0)
		art->stage = ART_READY;
	else if (art->stage == ART_EMBEDDED && art->folder_file[0] != '\0')
	{
		/* 3. nothing inside the track: the folder's cover */
		art->stage = ART_FOLDER_FILE;
		start_job(art, art->folder_file);
	}
	else
		art->stage = ART_NONE;
}

void	art_show(t_art *art)
{
	t_cover_in	in;
	t_text		out;

	if (art->stage != ART_READY || art->is_shown)
		return ;
	in.kind = art->kind;
	in.data = art->data;
	in.box = art->box;
	out = text_init(art->placed, ART_DATA_CAP + PLACED_EXTRA);
	cover_put(&out, &in);
	term_write(out.data, out.len);
	art->is_shown = true;
}

/* the screen was cleared under us: the picture must be put again */
void	art_drop(t_art *art)
{
	art->is_shown = false;
}

/* by TERM: tmux passes a picture only when asked to and when the
** terminal around it takes kitty's protocol; ghostty and kitty take it
** directly, foot takes sixel; letters work everywhere. (TMUX alone
** says nothing: a window opened from inside tmux inherits it without
** being in tmux) */
static t_cover_kind	detect_kind(void)
{
	const char	*term;

	term = getenv("TERM");
	if (term == NULL)
		term = "";
	if (!exec_has("chafa"))
		return (COVER_OFF);
	if (strncmp(term, "tmux", 4) == 0 || strncmp(term, "screen", 6) == 0)
	{
		if (getenv("TMUX") != NULL && tmux_passes_kitty())
			return (COVER_KITTY_TMUX);
		return (COVER_SYMBOLS);
	}
	if (strstr(term, "ghostty") != NULL || strstr(term, "kitty") != NULL)
		return (COVER_KITTY);
	if (strncmp(term, "foot", 4) == 0)
		return (COVER_SIXEL);
	return (COVER_SYMBOLS);
}

/* asks tmux two things: the TERM of the terminal it is shown in, and
** whether this pane may send escape sequences past it. Their answer is
** one line, like "xterm-ghostty on" */
static bool	tmux_passes_kitty(void)
{
	char		answer[128];
	size_t		len;
	char *const	argv[] = {"tmux", "display-message", "-p",
		"#{client_termname} #{allow-passthrough}", NULL};

	if (!exec_has("tmux"))
		return (false);
	read_output(argv, answer, sizeof(answer));
	answer[strcspn(answer, "\n")] = '\0';
	len = strlen(answer);
	if (strstr(answer, "ghostty") == NULL && strstr(answer, "kitty") == NULL)
		return (false);
	return ((len > 3 && strcmp(answer + len - 3, " on") == 0)
		|| (len > 4 && strcmp(answer + len - 4, " all") == 0));
}

/* chafa before 1.16 stops at an option it doesn't know: --probe is
** given only to a chafa whose help lists it */
static bool	chafa_has_probe(void)
{
	char		help[HELP_CAP];
	char *const	argv[] = {"chafa", "--help", NULL};

	read_output(argv, help, sizeof(help));
	return (strstr(help, "--probe") != NULL);
}

/* runs a program to its end and keeps the start of what it printed
** (cap - 1 bytes at most), as a string; empty when it could not run */
static void	read_output(char *const *argv, char *out, size_t cap)
{
	char		rest[512];
	int			from_it[2];
	size_t		len;
	ssize_t		got;
	pid_t		pid;
	t_exec_job	job;

	out[0] = '\0';
	if (pipe2(from_it, O_CLOEXEC) != 0)
		return ;
	job = (t_exec_job){.argv = argv, .stdin_fd = -1,
		.stdout_fd = from_it[1]};
	pid = exec_start(&job);
	close(from_it[1]);
	len = 0;
	got = read(from_it[0], out, cap - 1);
	while (got > 0)
	{
		/* past the cap: read on and drop, so the program can end */
		if (len + (size_t)got < cap - 1)
		{
			len += (size_t)got;
			got = read(from_it[0], out + len, cap - 1 - len);
		}
		else
		{
			len = cap - 1;
			got = read(from_it[0], rest, sizeof(rest));
		}
	}
	close(from_it[0]);
	exec_wait(pid);
	out[len] = '\0';
}

/* a picture named like the track wins; else what is inside the track,
** with the folder's cover kept as the fallback */
static void	start(t_art *art)
{
	char	own[MPV_PATH_CAP];

	art->folder_file[0] = '\0';
	if (find_picture(art, COVER_PASS_OWN, own))
	{
		art->stage = ART_OWN_FILE;
		start_job(art, own);
		return ;
	}
	find_picture(art, COVER_PASS_FOLDER, art->folder_file);
	if (exec_has("ffmpeg"))
	{
		art->stage = ART_EMBEDDED;
		start_job(art, NULL);
	}
	else if (art->folder_file[0] != '\0')
	{
		art->stage = ART_FOLDER_FILE;
		start_job(art, art->folder_file);
	}
	else
		art->stage = ART_NONE;
}

/* chafa renders picture, or, for NULL, what ffmpeg pulls out of the
** track; its output comes back on art->fd */
static void	start_job(t_art *art, const char *picture)
{
	static const char *const	FORMATS[COVER_KIND_COUNT] = {
	[COVER_OFF] = "symbols", [COVER_SYMBOLS] = "symbols",
	[COVER_KITTY] = "kitty", [COVER_SIXEL] = "sixels",
	[COVER_KITTY_TMUX] = "kitty"};
	char						format[16];
	char						pass[8];
	char						probe[12];
	char						probe_off[8];
	char						size[32];
	char						ratio[32];
	char						source[MPV_PATH_CAP];
	int							from_chafa[2];
	int							from_ffmpeg[2];
	t_exec_job					job;

	art->len = 0;
	from_ffmpeg[0] = -1;
	from_ffmpeg[1] = -1;
	if (pipe2(from_chafa, O_CLOEXEC) != 0)
	{
		art->stage = ART_NONE;
		return ;
	}
	/* 1. ffmpeg: the track's first picture as a PNG, into a pipe */
	if (picture == NULL && pipe2(from_ffmpeg, O_CLOEXEC) == 0)
	{
		char *const	ffmpeg[] = {"ffmpeg", "-v", "error", "-i", art->path,
			"-an", "-map", "0:v:0", "-frames:v", "1", "-c:v", "png", "-f",
			"image2pipe", "-", NULL};

		job = (t_exec_job){.argv = ffmpeg, .stdin_fd = -1,
			.stdout_fd = from_ffmpeg[1], .dies_with_parent = true};
		art->ffmpeg_pid = exec_start(&job);
		close(from_ffmpeg[1]);
	}
	/* 2. chafa: from the file, or from that pipe ("-") */
	snprintf(format, sizeof(format), "%s", FORMATS[art->kind]);
	snprintf(size, sizeof(size), "%dx%d", art->box.w, art->box.h);
	snprintf(ratio, sizeof(ratio), "%d/100", art->cell_ratio_pct);
	snprintf(source, sizeof(source), "-");
	if (picture != NULL)
		snprintf(source, sizeof(source), "%s", picture);
	/* said outright, never guessed: chafa's guess would follow TMUX */
	snprintf(pass, sizeof(pass), "none");
	if (art->kind == COVER_KITTY_TMUX)
		snprintf(pass, sizeof(pass), "tmux");
	/* "--polite on" twice where chafa has no --probe: the list keeps
	** its length, and saying an option again changes nothing */
	snprintf(probe, sizeof(probe), "--polite");
	snprintf(probe_off, sizeof(probe_off), "on");
	if (art->has_probe)
	{
		snprintf(probe, sizeof(probe), "--probe");
		snprintf(probe_off, sizeof(probe_off), "off");
	}
	char *const	chafa[] = {"chafa", "--format", format, "--passthrough",
		pass, "--size", size, "--animate", "off", "--polite", "on",
		probe, probe_off, "--font-ratio", ratio, "--colors", "full",
		source, NULL};

	job = (t_exec_job){.argv = chafa, .stdin_fd = from_ffmpeg[0],
		.stdout_fd = from_chafa[1], .dies_with_parent = true};
	art->chafa_pid = exec_start(&job);
	close(from_chafa[1]);
	if (from_ffmpeg[0] >= 0)
		close(from_ffmpeg[0]);
	/* 3. the loop reads the picture as it comes */
	art->fd = from_chafa[0];
	fcntl(art->fd, F_SETFL, O_NONBLOCK);
}

static void	cancel(t_art *art)
{
	if (art->fd >= 0)
		close(art->fd);
	art->fd = -1;
	exec_stop(art->chafa_pid);
	exec_stop(art->ffmpeg_pid);
	art->chafa_pid = 0;
	art->ffmpeg_pid = 0;
	art->len = 0;
}

/* take the picture off the screen; draw puts its frame there next */
static void	hide(t_art *art)
{
	char		buf[128];
	t_cover_in	in;
	t_text		out;

	if (!art->is_shown)
		return ;
	art->is_shown = false;
	in = (t_cover_in){art->kind, art->data, art->box};
	out = text_init(buf, sizeof(buf));
	cover_put_clear(&out, &in);
	term_write(out.data, out.len);
}

/* the path of the picture that pass picks in the track's folder */
static bool	find_picture(t_art *art, t_cover_pass pass, char *out)
{
	t_files_list	list;
	char			dir[MPV_PATH_CAP];
	char			*slash;
	int32_t			index;
	int				wrote;

	out[0] = '\0';
	wrote = 0;
	snprintf(dir, sizeof(dir), "%s", art->path);
	slash = strrchr(dir, '/');
	if (slash == NULL || slash == dir)
		return (false);
	*slash = '\0';
	if (!files_list(&list, dir))
		return (false);
	index = cover_pick(list.name, list.count, slash + 1, pass);
	if (index >= 0)
		wrote = snprintf(out, MPV_PATH_CAP, "%s/%s", dir, list.name[index]);
	files_list_free(&list);
	/* a path too long to hold is no picture */
	if (index < 0 || wrote < 0 || wrote >= MPV_PATH_CAP)
		out[0] = '\0';
	return (out[0] != '\0');
}
