/* tests/core/draw/draw_test.h: a small terminal: it takes a frame's
** escape text and keeps what each cell shows, so a test can read the
** screen the way a person would. It knows only what draw writes: cursor
** moves, the three line clears, colours (ignored) and the title. */
#ifndef DRAW_TEST_H
# define DRAW_TEST_H

# include <stdlib.h>
# include "core/draw/draw.h"
# include "core/layout/layout.h"
# include "core/mpv/mpv.h"
# include "core/text/text.h"
# include "core/ui/ui.h"
# include "tests/lib/wtest.h"

# define SCREEN_COLS 130
# define SCREEN_ROWS 42
# define FRAME_CAP 65536

typedef struct s_screen
{
	uint32_t	cell[SCREEN_ROWS][SCREEN_COLS];
	int32_t		cols;
	int32_t		rows;
	int32_t		x;
	int32_t		y;
	bool		is_overflowed;
	char		title[512];
}	t_screen;

typedef struct s_draw_test
{
	t_mpv		*mpv;
	t_ui		ui;
	t_layout	layout;
	t_layout_in	place;
	t_draw_in	in;
	t_screen	screen;
	char		frame[FRAME_CAP];
}	t_draw_test;

/* every cell holds fill, so a test can see what a frame left alone */
static inline void	screen_init(t_screen *s, int32_t cols, int32_t rows,
						uint32_t fill)
{
	int32_t	x;
	int32_t	y;

	memset(s, 0, sizeof(*s));
	s->cols = cols;
	s->rows = rows;
	s->x = 1;
	s->y = 1;
	for (y = 0; y < SCREEN_ROWS; y++)
	{
		for (x = 0; x < SCREEN_COLS; x++)
			s->cell[y][x] = fill;
	}
}

static inline void	screen_set(t_screen *s, int32_t x, int32_t y,
						uint32_t cp)
{
	if (x < 1 || y < 1 || x > s->cols || y > s->rows)
		s->is_overflowed = true;
	else
		s->cell[y][x] = cp;
}

/* one CSI sequence: p is after "ESC ["; returns the byte after it */
static inline const char	*screen_csi(t_screen *s, const char *p)
{
	int32_t	number[2];
	int32_t	count;
	int32_t	x;

	number[0] = 0;
	number[1] = 0;
	count = 0;
	while ((*p >= '0' && *p <= '9') || *p == ';')
	{
		if (*p == ';')
			count++;
		else if (count < 2)
			number[count] = number[count] * 10 + (*p - '0');
		p++;
	}
	if (*p == 'H')
	{
		s->y = number[0];
		s->x = number[1];
		if (s->x < 1 || s->y < 1 || s->x > s->cols || s->y > s->rows)
			s->is_overflowed = true;
	}
	for (x = 1; *p == 'K' && x <= s->cols; x++)
	{
		if ((number[0] == 0 && x >= s->x) || (number[0] == 1 && x <= s->x)
			|| number[0] == 2)
			screen_set(s, x, s->y, ' ');
	}
	return (p + 1);
}

/* the code point at p and its bytes (the tests feed valid UTF-8 or the
** U+FFFD draw puts in place of broken bytes) */
static inline size_t	screen_decode(const char *p, uint32_t *cp)
{
	const unsigned char	*s;
	size_t				n;
	size_t				k;

	s = (const unsigned char *)p;
	n = 1;
	if (s[0] >= 0xf0)
		n = 4;
	else if (s[0] >= 0xe0)
		n = 3;
	else if (s[0] >= 0xc0)
		n = 2;
	*cp = s[0];
	if (n > 1)
		*cp = s[0] & (0xffu >> (n + 1));
	for (k = 1; k < n; k++)
		*cp = (*cp << 6) | (s[k] & 0x3f);
	return (n);
}

static inline void	screen_feed(t_screen *s, const char *p)
{
	char		one[8];
	t_text		t;
	uint32_t	cp;
	size_t		len;

	while (*p != '\0')
	{
		if (p[0] == '\033' && p[1] == '[')
			p = screen_csi(s, p + 2);
		else if (p[0] == '\033' && p[1] == ']')
		{
			len = strcspn(p, "\a");
			snprintf(s->title, sizeof(s->title), "%.*s", (int)len - 4,
				p + 4);
			p += len + 1;
		}
		else
		{
			p += screen_decode(p, &cp);
			t = text_init(one, sizeof(one));
			text_put_cp(&t, cp);
			/* a wide letter takes two cells; the second holds 0 */
			if (text_width(one) >= 1)
				screen_set(s, s->x, s->y, cp);
			if (text_width(one) == 2)
				screen_set(s, s->x + 1, s->y, 0);
			s->x += text_width(one);
		}
	}
}

/* row y as text, without the spaces at its end */
static inline const char	*screen_row(const t_screen *s, int32_t y,
								char *out, size_t cap)
{
	t_text	t;
	int32_t	x;

	t = text_init(out, cap);
	for (x = 1; x <= s->cols; x++)
	{
		if (s->cell[y][x] != 0)
			text_put_cp(&t, s->cell[y][x]);
	}
	while (t.len > 0 && out[t.len - 1] == ' ')
		out[--t.len] = '\0';
	return (out);
}

/* a player in the middle of track 2 of 6, at cols x rows */
static inline void	draw_test_init(t_draw_test *t, int32_t cols,
						int32_t rows)
{
	static const char *const	names[] = {"01 - one", "02 - two",
		"03 - three", "04 - four", "05 - five", "10 - 日本語 ไทย"};
	size_t						i;

	memset(t, 0, sizeof(*t));
	t->mpv = malloc(sizeof(*t->mpv));
	if (t->mpv == NULL)
		exit(1);
	mpv_init(t->mpv);
	t->mpv->is_idle = false;
	t->mpv->pos_s = 12;
	t->mpv->duration_s = 40;
	t->mpv->volume_pct = 50;
	t->mpv->samplerate_hz = 44100;
	t->mpv->bitrate_bps = 123456;
	snprintf(t->mpv->title, MPV_TEXT_CAP, "Test Tone 2");
	snprintf(t->mpv->artist, MPV_TEXT_CAP, "The Sines");
	snprintf(t->mpv->album, MPV_TEXT_CAP, "Scratch Album");
	snprintf(t->mpv->date, MPV_TEXT_CAP, "2026-12-11");
	snprintf(t->mpv->codec, MPV_TEXT_CAP, "flac");
	snprintf(t->mpv->path, MPV_PATH_CAP, "/m/02 - two.flac");
	t->mpv->queue_count = 6;
	t->mpv->queue_cur = 1;
	for (i = 0; i < 6; i++)
		snprintf(t->mpv->queue_name[i], QUEUE_NAME_CAP, "%s", names[i]);
	ui_init(&t->ui);
	t->place.cols = cols;
	t->place.rows = rows;
	t->place.has_cover = true;
	t->place.has_queue = true;
	t->place.duration_s = t->mpv->duration_s;
	t->in.mpv = t->mpv;
	t->in.ui = &t->ui;
	t->in.layout = &t->layout;
	t->in.now_ms = 1000;
}

/* place, sync, draw, and show the frame on a screen full of fill.
** 0 when the frame fitted its buffer and the window */
static inline int	draw_test_render(t_draw_test *t, uint32_t fill)
{
	t_ui_view	view;
	t_text		out;

	t->place.shows_help = t->ui.shows_help;
	layout_place(&t->layout, &t->place);
	view.mpv = t->mpv;
	view.layout = &t->layout;
	view.now_ms = t->in.now_ms;
	ui_sync(&t->ui, &view);
	out = text_init(t->frame, sizeof(t->frame));
	draw_frame(&out, &t->in);
	CHECK(!out.full);
	screen_init(&t->screen, t->place.cols, t->place.rows, fill);
	screen_feed(&t->screen, t->frame);
	CHECK(!t->screen.is_overflowed);
	return (0);
}

#endif
