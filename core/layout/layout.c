/* core/layout/layout.c: where every part of the screen goes.
** core/layout/CONTRACT.md */
#include <string.h>
#include "core/layout/layout.h"

/* below this nothing useful fits */
#define MIN_COLS 16
#define MIN_ROWS 3
/* the rows of the info block: title, artist, album, format */
#define INFO_ROWS 4
/* a button, and the three of them with a space between */
#define BUTTON_COLS 4
#define BUTTONS_COLS 14
/* "vol " and the "100%" after the volume bar */
#define VOL_WORD_COLS 4
#define VOL_VALUE_COLS 4
#define GAP_COLS 3

static void		place_body(t_layout *out, const t_layout_in *in);
static void		place_bar(t_layout *out, int32_t row);
static void		place_controls(t_layout *out, int32_t row);
static t_box	box(int32_t x, int32_t y, int32_t w, int32_t h);
static int32_t	time_cols(double duration_s);
static int32_t	cell_ratio_pct(const t_layout_in *in);

void	layout_place(t_layout *out, const t_layout_in *in)
{
	int32_t	pad_x;
	int32_t	pad_y;
	int32_t	x;
	int32_t	w;
	int32_t	row;

	memset(out, 0, sizeof(*out));
	out->cols = in->cols;
	out->rows = in->rows;
	out->cell_ratio_pct = cell_ratio_pct(in);
	out->time_cols = time_cols(in->duration_s);
	if (in->cols < MIN_COLS || in->rows < MIN_ROWS)
	{
		out->is_too_small = true;
		return ;
	}
	/* 1. a margin when there is room for one */
	pad_x = 0;
	if (in->cols >= 40)
		pad_x = 2;
	pad_y = 0;
	if (in->rows >= 11)
		pad_y = 1;
	x = 1 + pad_x;
	w = in->cols - 2 * pad_x;
	/* 2. from the bottom up: hint, controls, bar */
	row = in->rows - pad_y;
	if (in->rows >= 7)
	{
		out->part[LAYOUT_HINT] = box(x, row, w, 1);
		row--;
	}
	out->body = box(x, 1 + pad_y, w, row - 2 - pad_y);
	place_controls(out, row);
	place_bar(out, row - 1);
	/* 3. the body is the rest, less one empty row above the bar */
	if (in->rows >= 9)
		out->body.h--;
	place_body(out, in);
}

t_layout_part	layout_hit(const t_layout *layout, int32_t x, int32_t y)
{
	size_t	part;
	t_box	b;

	for (part = LAYOUT_NONE + 1; part < LAYOUT_PART_COUNT; part++)
	{
		b = layout->part[part];
		if (b.w > 0 && x >= b.x && x < b.x + b.w
			&& y >= b.y && y < b.y + b.h)
			return ((t_layout_part)part);
	}
	return (LAYOUT_NONE);
}

/* out->body is set: split it into cover, info and the queue */
static void	place_body(t_layout *out, const t_layout_in *in)
{
	t_box	body;
	int32_t	cover_w;
	int32_t	cover_h;
	int32_t	limit;

	body = out->body;
	if (in->shows_help)
	{
		out->help = body;
		return ;
	}
	out->info = body;
	if (out->info.h > INFO_ROWS)
		out->info.h = INFO_ROWS;
	/* 1. the cover: square on screen, at most 45 % of the window */
	if (in->has_cover && body.h >= 5 && in->cols >= 46)
	{
		cover_h = body.h;
		cover_w = (cover_h * 100 + out->cell_ratio_pct / 2)
			/ out->cell_ratio_pct;
		limit = in->cols * 45 / 100;
		if (cover_w > limit)
		{
			cover_w = limit;
			cover_h = cover_w * out->cell_ratio_pct / 100;
		}
		out->cover = box(body.x, body.y, cover_w, cover_h);
		out->info.x += cover_w + GAP_COLS;
		out->info.w -= cover_w + GAP_COLS;
	}
	/* 2. the queue: a heading under the info, then the list */
	if (in->has_queue && body.h >= INFO_ROWS + 2)
	{
		out->head = box(out->info.x, body.y + INFO_ROWS, out->info.w, 1);
		out->part[LAYOUT_LIST] = box(out->info.x, body.y + INFO_ROWS + 1,
				out->info.w, body.h - INFO_ROWS - 1);
	}
}

/* "0:02  ━━━●────  0:40"; too narrow for a bar: just the two times */
static void	place_bar(t_layout *out, int32_t row)
{
	t_box	body;
	int32_t	bar_cols;

	body = out->body;
	bar_cols = body.w - 2 * out->time_cols - 4;
	if (bar_cols < 4)
	{
		out->time_left = box(body.x, row, body.w, 1);
		return ;
	}
	out->time_left = box(body.x, row, out->time_cols, 1);
	out->part[LAYOUT_BAR] = box(body.x + out->time_cols + 2, row,
			bar_cols, 1);
	out->time_right = box(body.x + body.w - out->time_cols, row,
			out->time_cols, 1);
}

static void	place_controls(t_layout *out, int32_t row)
{
	static const int32_t	BAR_COLS[] = {10, 6, 0, 10, 6, 0};
	t_box					body;
	int32_t					shuffle_cols;
	int32_t					repeat_cols;
	int32_t					vol_cols;
	size_t					choice;

	body = out->body;
	out->part[LAYOUT_PREV] = box(body.x, row, BUTTON_COLS, 1);
	out->part[LAYOUT_TOGGLE] = box(body.x + 5, row, BUTTON_COLS, 1);
	out->part[LAYOUT_NEXT] = box(body.x + 10, row, BUTTON_COLS, 1);
	/* 1. the first choice that fits: long words before short ones, a
	**    long volume bar before a short one or none */
	choice = 0;
	while (choice < 6)
	{
		out->has_short_labels = (choice >= 3);
		shuffle_cols = 7;
		repeat_cols = 10;
		if (out->has_short_labels)
		{
			shuffle_cols = 4;
			repeat_cols = 7;
		}
		vol_cols = VOL_WORD_COLS + VOL_VALUE_COLS + BAR_COLS[choice];
		if (BAR_COLS[choice] > 0)
			vol_cols++;
		if (BUTTONS_COLS + shuffle_cols + repeat_cols + vol_cols
			+ 3 * GAP_COLS <= body.w)
			break ;
		choice++;
	}
	/* 2. no room for the words: the volume alone, or nothing */
	if (choice == 6)
	{
		out->has_short_labels = false;
		if (BUTTONS_COLS + 2 + VOL_WORD_COLS + VOL_VALUE_COLS <= body.w)
			out->part[LAYOUT_MUTE] = box(body.x + body.w - VOL_VALUE_COLS,
					row, VOL_VALUE_COLS, 1);
		return ;
	}
	/* 3. words after the buttons, the volume against the right edge */
	out->part[LAYOUT_SHUFFLE] = box(body.x + BUTTONS_COLS + GAP_COLS, row,
			shuffle_cols, 1);
	out->part[LAYOUT_REPEAT] = box(body.x + BUTTONS_COLS + 2 * GAP_COLS
			+ shuffle_cols, row, repeat_cols, 1);
	out->part[LAYOUT_MUTE] = box(body.x + body.w - VOL_VALUE_COLS, row,
			VOL_VALUE_COLS, 1);
	if (BAR_COLS[choice] > 0)
		out->part[LAYOUT_VOLBAR] = box(body.x + body.w - VOL_VALUE_COLS - 1
				- BAR_COLS[choice], row, BAR_COLS[choice], 1);
}

static t_box	box(int32_t x, int32_t y, int32_t w, int32_t h)
{
	t_box	b;

	b.x = x;
	b.y = y;
	b.w = w;
	b.h = h;
	return (b);
}

/* "9:59" is 4 columns, "59:59" 5, "9:59:59" 7 */
static int32_t	time_cols(double duration_s)
{
	if (duration_s < 600)
		return (4);
	if (duration_s < 3600)
		return (5);
	if (duration_s < 36000)
		return (7);
	return (8);
}

static int32_t	cell_ratio_pct(const t_layout_in *in)
{
	int32_t	pct;

	if (in->cell_w_px <= 0 || in->cell_h_px <= 0)
		return (50);
	pct = in->cell_w_px * 100 / in->cell_h_px;
	if (pct < 30)
		pct = 30;
	if (pct > 80)
		pct = 80;
	return (pct);
}
