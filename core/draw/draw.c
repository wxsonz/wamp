/* core/draw/draw.c: the screen as terminal escape text, part by part,
** each at the box core/layout gave it. core/draw/CONTRACT.md */
#include <string.h>
#include "core/draw/draw.h"
#include "core/text/text.h"

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define DIM "\033[90m"
#define ACCENT "\033[34m"
#define LIVE "\033[1;34m"
#define REVERSE "\033[7m"
#define WARN "\033[31m"
/* the widest keys column in HELP, and the gap after it */
#define HELP_KEY_COLS 14
#define LINE_CAP 512

typedef struct s_help_row
{
	const char	*keys;
	const char	*does;
}	t_help_row;

/* the same keys as BINDS in core/ui */
static const t_help_row	HELP[] = {
	{"space  p", "play / pause"},
	{"h  l   ← →", "seek 5 s back / on"},
	{"H  L", "seek 30 s back / on  (or shift ← →)"},
	{"0   1-9", "start of the track / jump to 10-90 %"},
	{"j  k   ↓ ↑", "move in the queue"},
	{"gg  G", "top / bottom of the queue"},
	{"^d  ^u", "half a list down / up"},
	{"enter", "play the highlighted track"},
	{"n  N", "next / previous track"},
	{"-  +", "volume down / up"},
	{"m  r  s", "mute / repeat off, all, one / shuffle"},
	{"q", "quit"},
	{"mouse", "click or drag the bars, click the buttons,"},
	{"", "double-click a track, wheel: volume or list"},
};

static void		draw_body(t_text *out, const t_draw_in *in);
static void		draw_cover_row(t_text *out, const t_draw_in *in,
					int32_t i);
static void		draw_info_row(t_text *out, const t_mpv *mpv, int32_t i,
					int32_t cols);
static void		draw_list_row(t_text *out, const t_draw_in *in,
					int32_t y);
static void		draw_help(t_text *out, const t_layout *layout);
static void		draw_bar(t_text *out, const t_draw_in *in);
static void		draw_controls(t_text *out, const t_draw_in *in);
static void		draw_hint(t_text *out, const t_draw_in *in);
static void		put_shown_title(t_text *out, const t_mpv *mpv);
static void		put_time(t_text *out, double secs, int32_t cols);
static void		move_to(t_text *out, int32_t x, int32_t y);
static int32_t	bar_filled(double part, double whole, int32_t cells);

void	draw_frame(t_text *out, const t_draw_in *in)
{
	const t_layout	*layout;
	char			title[MPV_TEXT_CAP + 8];
	t_text			line;
	int32_t			row;

	layout = in->layout;
	/* 1. the window's title: the player's name, then the track */
	line = text_init(title, sizeof(title));
	if (!in->mpv->is_idle)
		put_shown_title(&line, in->mpv);
	text_put(out, "\033]2;wamp");
	if (title[0] != '\0')
		text_put(out, " — ");
	text_put_clip(out, title, MPV_TEXT_CAP);
	text_put(out, "\a");
	/* 2. a window nothing fits in */
	if (layout->is_too_small)
	{
		for (row = 1; row <= layout->rows; row++)
			text_putf(out, "\033[%d;1H\033[2K", row);
		move_to(out, 1, 1);
		text_put_clip(out, "too small", layout->cols);
		return ;
	}
	/* 3. rows outside the body are cleared whole; the body redraws its
	**    own rows cell by cell around the cover box, so a picture in
	**    that box is never touched */
	for (row = 1; row <= layout->rows; row++)
	{
		if (row < layout->body.y || row >= layout->body.y + layout->body.h)
			text_putf(out, "\033[%d;1H\033[2K", row);
	}
	/* 4. the parts */
	if (in->ui->shows_help)
		draw_help(out, layout);
	else
		draw_body(out, in);
	draw_bar(out, in);
	draw_controls(out, in);
	draw_hint(out, in);
	text_put(out, RESET);
}

void	draw_status(t_text *out, const t_mpv *mpv, bool as_json)
{
	char		title[MPV_TEXT_CAP];
	t_text		line;
	const char	*state;

	line = text_init(title, sizeof(title));
	state = "playing";
	if (mpv->is_idle)
		state = "stopped";
	else if (mpv->is_paused || mpv->is_at_end)
		state = "paused";
	if (!mpv->is_idle)
		put_shown_title(&line, mpv);
	if (!as_json)
	{
		text_put(out, state);
		if (!mpv->is_idle)
		{
			text_put(out, "\t");
			text_put_clip(out, title, MPV_TEXT_CAP);
			text_put(out, "\t");
			put_time(out, mpv->pos_s, 0);
			text_put(out, "/");
			put_time(out, mpv->duration_s, 0);
			text_putf(out, "\tvol %d%%", mpv->volume_pct);
		}
		text_put(out, "\n");
		return ;
	}
	text_putf(out, "{\"state\":\"%s\",\"title\":", state);
	text_put_json(out, title);
	text_put(out, ",\"artist\":");
	text_put_json(out, mpv->artist);
	text_put(out, ",\"album\":");
	text_put_json(out, mpv->album);
	text_put(out, ",\"path\":");
	text_put_json(out, mpv->path);
	text_putf(out, ",\"position_s\":%.3f,\"duration_s\":%.3f,"
		"\"volume_pct\":%d,\"is_muted\":%s,\"queue_index\":%d,"
		"\"queue_count\":%u}\n", mpv->pos_s, mpv->duration_s,
		mpv->volume_pct, mpv->is_muted ? "true" : "false",
		mpv->queue_cur, mpv->queue_count);
}

/* the cover box (when it has no picture), then info, heading and list */
static void	draw_body(t_text *out, const t_draw_in *in)
{
	const t_layout	*layout;
	int32_t			i;
	int32_t			y;

	layout = in->layout;
	for (i = 0; i < layout->body.h; i++)
	{
		y = layout->body.y + i;
		/* 1. left of the text: the margin, the cover's row, the gap;
		**    or, on a row with no cover, nothing at all */
		if (layout->cover.w > 0 && i < layout->cover.h)
		{
			if (layout->cover.x > 1)
			{
				move_to(out, layout->cover.x - 1, y);
				text_put(out, "\033[1K");
			}
			draw_cover_row(out, in, i);
			move_to(out, layout->cover.x + layout->cover.w, y);
			text_put_repeat(out, " ", layout->info.x - layout->cover.x
				- layout->cover.w);
		}
		else
		{
			move_to(out, layout->info.x, y);
			text_put(out, "\033[1K");
		}
		/* 2. the text, then clear what an older frame left after it */
		move_to(out, layout->info.x, y);
		if (i < layout->info.h)
			draw_info_row(out, in->mpv, i, layout->info.w);
		else if (layout->head.w > 0 && y == layout->head.y)
			text_putf(out, DIM "queue %d/%u", in->mpv->queue_cur + 1,
				in->mpv->queue_count);
		else if (layout->part[LAYOUT_LIST].w > 0
			&& y >= layout->part[LAYOUT_LIST].y)
			draw_list_row(out, in, y);
		text_put(out, RESET "\033[K");
	}
}

/* row i of the frame that stands in for a picture; with art on screen
** these cells belong to the picture and get nothing */
static void	draw_cover_row(t_text *out, const t_draw_in *in, int32_t i)
{
	t_box	cover;
	int32_t	inner;

	cover = in->layout->cover;
	inner = cover.w - 2;
	if (in->has_art)
		return ;
	move_to(out, cover.x, cover.y + i);
	text_put(out, DIM);
	if (inner < 1 || cover.h < 3)
		text_put_repeat(out, " ", cover.w);
	else if (i == 0 || i == cover.h - 1)
	{
		text_put(out, i == 0 ? "╭" : "╰");
		text_put_repeat(out, "─", inner);
		text_put(out, i == 0 ? "╮" : "╯");
	}
	else
	{
		text_put(out, "│");
		if (i == cover.h / 2)
		{
			text_put_repeat(out, " ", inner / 2);
			text_put(out, "♪");
			text_put_repeat(out, " ", inner - inner / 2 - 1);
		}
		else
			text_put_repeat(out, " ", inner);
		text_put(out, "│");
	}
	text_put(out, RESET);
}

/* row 0: title; 1: artist; 2: album and year; 3: format */
static void	draw_info_row(t_text *out, const t_mpv *mpv, int32_t i,
					int32_t cols)
{
	char	buf[LINE_CAP];
	t_text	line;

	line = text_init(buf, sizeof(buf));
	if (mpv->is_idle)
	{
		if (i == 0)
			text_put_clip(out, "nothing playing", cols);
		return ;
	}
	if (i == 0)
	{
		put_shown_title(&line, mpv);
		text_put(out, BOLD);
	}
	if (i == 1)
	{
		text_put(&line, mpv->artist);
		text_put(out, ACCENT);
	}
	if (i == 2)
	{
		text_put(&line, mpv->album);
		if (mpv->album[0] != '\0' && strlen(mpv->date) >= 4)
			text_putf(&line, " · %.4s", mpv->date);
	}
	if (i == 3)
	{
		text_put(out, DIM);
		text_put(&line, mpv->codec);
		if (mpv->samplerate_hz > 0)
			text_putf(&line, " · %g kHz", mpv->samplerate_hz / 1000.0);
		if (mpv->bitrate_bps > 0)
			text_putf(&line, " · %d kbps",
				(mpv->bitrate_bps + 500) / 1000);
	}
	text_put_clip(out, buf, cols);
}

/* " ▸ 12  name": the mark, the number, the name; the highlighted row is
** reversed across the list's whole width */
static void	draw_list_row(t_text *out, const t_draw_in *in, int32_t y)
{
	t_box		list;
	int32_t		index;
	int32_t		number_cols;
	int32_t		used;
	uint32_t	count;

	list = in->layout->part[LAYOUT_LIST];
	index = in->ui->top + y - list.y;
	if (index < 0 || index >= (int32_t)in->mpv->queue_count)
		return ;
	number_cols = 1;
	for (count = in->mpv->queue_count; count >= 10; count /= 10)
		number_cols++;
	if (list.w < number_cols + 6)
		return ;
	if (index == in->ui->sel)
		text_put(out, REVERSE);
	if (index == in->mpv->queue_cur)
		text_put(out, LIVE " ▸ ");
	else
		text_put(out, "   ");
	text_putf(out, "%*d  ", number_cols, index + 1);
	used = number_cols + 5;
	used += text_put_clip(out, in->mpv->queue_name[index],
			list.w - used - 1);
	if (index == in->ui->sel)
		text_put_repeat(out, " ", list.w - used);
}

static void	draw_help(t_text *out, const t_layout *layout)
{
	t_box	help;
	int32_t	count;
	int32_t	i;

	help = layout->help;
	count = (int32_t)(sizeof(HELP) / sizeof(HELP[0]));
	for (i = 0; i < help.h; i++)
	{
		move_to(out, help.x, help.y + i);
		text_put(out, "\033[1K");
		if (i < count && help.w > HELP_KEY_COLS)
		{
			text_put(out, ACCENT);
			text_put(out, HELP[i].keys);
			text_put(out, RESET);
			text_put_repeat(out, " ",
				HELP_KEY_COLS - text_width(HELP[i].keys));
			text_put_clip(out, HELP[i].does, help.w - HELP_KEY_COLS);
		}
		text_put(out, "\033[K");
	}
}

/* "0:02  ━━━●──────  0:40"; with no room for a bar, "0:02 / 0:40" */
static void	draw_bar(t_text *out, const t_draw_in *in)
{
	const t_layout	*layout;
	const t_mpv		*mpv;
	t_box			bar;
	double			pos_s;
	double			duration_s;
	int32_t			filled;

	layout = in->layout;
	mpv = in->mpv;
	bar = layout->part[LAYOUT_BAR];
	pos_s = 0;
	duration_s = 0;
	if (!mpv->is_idle)
	{
		pos_s = mpv->pos_s;
		duration_s = mpv->duration_s;
	}
	move_to(out, layout->time_left.x, layout->time_left.y);
	if (bar.w == 0)
	{
		char	buf[64];
		t_text	line;

		line = text_init(buf, sizeof(buf));
		put_time(&line, pos_s, 0);
		text_put(&line, " / ");
		put_time(&line, duration_s, 0);
		text_put_clip(out, buf, layout->time_left.w);
		return ;
	}
	text_put(out, BOLD);
	put_time(out, pos_s, layout->time_cols);
	text_put(out, RESET);
	/* the knob takes one cell: the filled part is what is left of it */
	filled = bar_filled(pos_s, duration_s, bar.w - 1);
	move_to(out, bar.x, bar.y);
	if (!mpv->is_paused)
		text_put(out, ACCENT);
	text_put_repeat(out, "━", filled);
	text_put(out, RESET BOLD "●" RESET DIM);
	text_put_repeat(out, "─", bar.w - 1 - filled);
	move_to(out, layout->time_right.x, layout->time_right.y);
	put_time(out, duration_s, layout->time_cols);
	text_put(out, RESET);
}

static void	draw_controls(t_text *out, const t_draw_in *in)
{
	const t_layout	*layout;
	const t_mpv		*mpv;
	const t_box		*part;
	bool			is_playing;
	int32_t			filled;

	layout = in->layout;
	mpv = in->mpv;
	part = layout->part;
	is_playing = (!mpv->is_idle && !mpv->is_paused && !mpv->is_at_end);
	/* 1. previous, play or pause, next */
	move_to(out, part[LAYOUT_PREV].x, part[LAYOUT_PREV].y);
	text_put(out, " ◂◂ ");
	move_to(out, part[LAYOUT_TOGGLE].x, part[LAYOUT_TOGGLE].y);
	if (is_playing)
		text_put(out, REVERSE ACCENT " ▮▮ " RESET);
	else
		text_put(out, REVERSE " ▶  " RESET);
	move_to(out, part[LAYOUT_NEXT].x, part[LAYOUT_NEXT].y);
	text_put(out, " ▸▸ ");
	/* 2. the two words: lit when on */
	if (part[LAYOUT_SHUFFLE].w > 0)
	{
		move_to(out, part[LAYOUT_SHUFFLE].x, part[LAYOUT_SHUFFLE].y);
		text_put(out, in->ui->is_shuffled ? LIVE : DIM);
		text_put(out, layout->has_short_labels ? "shuf" : "shuffle");
		text_put(out, RESET);
		move_to(out, part[LAYOUT_REPEAT].x, part[LAYOUT_REPEAT].y);
		text_put(out, mpv->loops_file || mpv->loops_queue ? LIVE : DIM);
		text_put(out, layout->has_short_labels ? "rep " : "repeat ");
		if (mpv->loops_file)
			text_put(out, "one");
		else if (mpv->loops_queue)
			text_put(out, "all");
		else
			text_put(out, "off");
		text_put(out, RESET);
	}
	/* 3. "vol ━━━━━───── 50%" against the right edge */
	if (part[LAYOUT_MUTE].w == 0)
		return ;
	if (part[LAYOUT_VOLBAR].w > 0)
	{
		filled = bar_filled(mpv->volume_pct, 100, part[LAYOUT_VOLBAR].w);
		move_to(out, part[LAYOUT_VOLBAR].x - 4, part[LAYOUT_VOLBAR].y);
		text_put(out, DIM "vol " RESET);
		if (!mpv->is_muted)
			text_put(out, ACCENT);
		else
			text_put(out, DIM);
		text_put_repeat(out, "━", filled);
		text_put(out, RESET DIM);
		text_put_repeat(out, "─", part[LAYOUT_VOLBAR].w - filled);
		text_put(out, RESET);
	}
	else
	{
		move_to(out, part[LAYOUT_MUTE].x - 4, part[LAYOUT_MUTE].y);
		text_put(out, DIM "vol " RESET);
	}
	move_to(out, part[LAYOUT_MUTE].x, part[LAYOUT_MUTE].y);
	if (mpv->is_muted)
		text_put(out, WARN "mute" RESET);
	else
	{
		if (mpv->volume_pct > 100)
			text_put(out, WARN);
		text_putf(out, "%3d%%" RESET, mpv->volume_pct);
	}
}

static void	draw_hint(t_text *out, const t_draw_in *in)
{
	static const char	LONG[] = "space pause · h/l seek · j/k queue · "
		"n/N track · -/+ vol · ? keys · q quit";
	static const char	SHORT[] = "? keys · q quit";
	t_box				hint;

	hint = in->layout->part[LAYOUT_HINT];
	if (hint.w == 0)
		return ;
	move_to(out, hint.x, hint.y);
	if (in->now_ms < in->ui->toast_until_ms)
	{
		text_put(out, ACCENT);
		text_put_clip(out, in->ui->toast, hint.w);
	}
	else
	{
		text_put(out, DIM);
		if (text_width(LONG) <= hint.w)
			text_put(out, LONG);
		else
			text_put_clip(out, SHORT, hint.w);
	}
	text_put(out, RESET);
}

/* mpv's title; when that is only the file's name, without its
** extension */
static void	put_shown_title(t_text *out, const t_mpv *mpv)
{
	const char	*base;
	const char	*dot;

	base = strrchr(mpv->path, '/');
	if (base == NULL)
		base = mpv->path;
	else
		base++;
	dot = strrchr(mpv->title, '.');
	if (mpv->title[0] == '\0')
		text_put(out, base);
	else if (strcmp(mpv->title, base) == 0 && dot != NULL
		&& dot != mpv->title)
		text_putn(out, mpv->title, (size_t)(dot - mpv->title));
	else
		text_put(out, mpv->title);
}

/* "3:07" or "1:03:07", right-aligned in cols (0: no padding) */
static void	put_time(t_text *out, double secs, int32_t cols)
{
	char	buf[32];
	t_text	line;
	int32_t	whole;

	whole = 0;
	if (secs > 0 && secs < 360000)
		whole = (int32_t)secs;
	line = text_init(buf, sizeof(buf));
	if (whole >= 3600 || cols >= 7)
		text_putf(&line, "%d:%02d:%02d", whole / 3600, whole % 3600 / 60,
			whole % 60);
	else
		text_putf(&line, "%d:%02d", whole / 60, whole % 60);
	text_putf(out, "%*s", cols, buf);
}

static void	move_to(t_text *out, int32_t x, int32_t y)
{
	text_putf(out, "\033[%d;%dH", y, x);
}

/* how many of cells are filled when part of whole is done */
static int32_t	bar_filled(double part, double whole, int32_t cells)
{
	int32_t	filled;

	if (whole <= 0 || part <= 0 || cells <= 0)
		return (0);
	filled = (int32_t)(part / whole * cells + 0.5);
	if (filled > cells)
		filled = cells;
	return (filled);
}
