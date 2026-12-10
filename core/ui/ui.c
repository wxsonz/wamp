/* core/ui/ui.c: what each key and mouse event means for the player.
** core/ui/CONTRACT.md */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "core/layout/layout.h"
#include "core/mpv/mpv.h"
#include "core/ui/ui.h"

#define SEEK_S 5
#define SEEK_FAR_S 30
#define VOLUME_STEP_PCT 5
#define WHEEL_VOLUME_PCT 2
#define WHEEL_ROWS 2
#define DOUBLE_CLICK_MS 450
#define TOAST_MS 1600

typedef enum e_act
{
	ACT_NONE,
	ACT_QUIT,
	ACT_TOGGLE,
	ACT_BACK,
	ACT_ON,
	ACT_BACK_FAR,
	ACT_ON_FAR,
	ACT_RESTART,
	ACT_DOWN,
	ACT_UP,
	ACT_TOP,
	ACT_BOTTOM,
	ACT_HALF_DOWN,
	ACT_HALF_UP,
	ACT_PLAY,
	ACT_NEXT,
	ACT_PREV,
	ACT_LOUDER,
	ACT_QUIETER,
	ACT_MUTE,
	ACT_REPEAT,
	ACT_SHUFFLE,
	ACT_HELP,
	ACT_COUNT
}	t_act;

typedef struct s_bind
{
	uint32_t	code;
	t_act		act;
}	t_bind;

/* the keys; the table in the contract and the help in core/draw say
** the same thing */
static const t_bind	BINDS[] = {
	{'q', ACT_QUIT}, {0x03, ACT_QUIT},
	{' ', ACT_TOGGLE}, {'p', ACT_TOGGLE},
	{'h', ACT_BACK}, {KEYS_LEFT, ACT_BACK},
	{'l', ACT_ON}, {KEYS_RIGHT, ACT_ON},
	{'H', ACT_BACK_FAR}, {KEYS_SHIFT_LEFT, ACT_BACK_FAR},
	{'L', ACT_ON_FAR}, {KEYS_SHIFT_RIGHT, ACT_ON_FAR},
	{'0', ACT_RESTART}, {KEYS_HOME, ACT_RESTART},
	{'j', ACT_DOWN}, {KEYS_DOWN, ACT_DOWN},
	{'k', ACT_UP}, {KEYS_UP, ACT_UP},
	{'g', ACT_TOP},
	{'G', ACT_BOTTOM}, {KEYS_END, ACT_BOTTOM},
	{0x04, ACT_HALF_DOWN}, {KEYS_PAGE_DOWN, ACT_HALF_DOWN},
	{0x15, ACT_HALF_UP}, {KEYS_PAGE_UP, ACT_HALF_UP},
	{'\r', ACT_PLAY}, {'\n', ACT_PLAY},
	{'n', ACT_NEXT}, {'N', ACT_PREV},
	{'+', ACT_LOUDER}, {'=', ACT_LOUDER}, {'-', ACT_QUIETER},
	{'m', ACT_MUTE}, {'r', ACT_REPEAT}, {'s', ACT_SHUFFLE},
	{'?', ACT_HELP},
};

/* what a press on each part of the screen does; the bars and the list
** need the cell, so they are handled where the press is read */
static const t_act	PART_ACTS[LAYOUT_PART_COUNT] = {
	[LAYOUT_PREV] = ACT_PREV,
	[LAYOUT_TOGGLE] = ACT_TOGGLE,
	[LAYOUT_NEXT] = ACT_NEXT,
	[LAYOUT_SHUFFLE] = ACT_SHUFFLE,
	[LAYOUT_REPEAT] = ACT_REPEAT,
	[LAYOUT_MUTE] = ACT_MUTE,
	[LAYOUT_HINT] = ACT_HELP,
};

static void	on_key(t_ui *ui, const t_ui_view *view, uint32_t code,
				t_text *asks);
static void	on_press(t_ui *ui, const t_ui_view *view,
				const t_keys_event *event, t_text *asks);
static void	on_wheel(t_ui *ui, const t_ui_view *view,
				const t_keys_event *event, t_text *asks);
static void	run(t_ui *ui, const t_ui_view *view, t_act act, t_text *asks);
static void	toggle(const t_ui *ui, const t_mpv *mpv, t_text *asks);
static void	step(t_ui *ui, const t_ui_view *view, int32_t by,
				t_text *asks);
static void	repeat(t_ui *ui, const t_ui_view *view, t_text *asks);
static void	move(t_ui *ui, const t_mpv *mpv, int32_t to);
static void	drag_to(const t_ui *ui, const t_ui_view *view, int32_t x,
				t_text *asks);
static void	say(t_ui *ui, uint64_t now_ms, const char *text);

void	ui_init(t_ui *ui)
{
	memset(ui, 0, sizeof(*ui));
	ui->follows = true;
	ui->seen_cur = -1;
	ui->click_index = -1;
}

void	ui_sync(t_ui *ui, const t_ui_view *view)
{
	const t_mpv	*mpv;
	int32_t		count;
	int32_t		rows;

	mpv = view->mpv;
	count = (int32_t)mpv->queue_count;
	rows = view->layout->part[LAYOUT_LIST].h;
	/* 1. other files in the queue: whatever shuffled it is gone */
	if (mpv->queue_set_hash != ui->seen_set_hash)
	{
		ui->seen_set_hash = mpv->queue_set_hash;
		ui->is_shuffled = false;
	}
	/* 2. another track started: the highlight goes with it */
	if (mpv->queue_cur != ui->seen_cur)
	{
		ui->seen_cur = mpv->queue_cur;
		if (mpv->queue_cur >= 0)
		{
			ui->sel = mpv->queue_cur;
			ui->follows = true;
		}
	}
	/* 3. a file mpv gave up on */
	if (mpv->error_count != ui->seen_errors)
	{
		ui->seen_errors = mpv->error_count;
		say(ui, view->now_ms, "can't play that file");
	}
	/* 4. keep the highlight in the queue and, when following, in view */
	if (ui->sel > count - 1)
		ui->sel = count - 1;
	if (ui->sel < 0)
		ui->sel = 0;
	if (ui->follows && ui->sel < ui->top)
		ui->top = ui->sel;
	if (ui->follows && rows > 0 && ui->sel >= ui->top + rows)
		ui->top = ui->sel - rows + 1;
	if (ui->top > count - rows)
		ui->top = count - rows;
	if (ui->top < 0)
		ui->top = 0;
}

void	ui_event(t_ui *ui, const t_ui_view *view,
			const t_keys_event *event, t_text *asks)
{
	switch (event->kind)
	{
	case KEYS_KEY:
		on_key(ui, view, event->code, asks);
		break ;
	case KEYS_PRESS:
		on_press(ui, view, event, asks);
		break ;
	case KEYS_DRAG:
		drag_to(ui, view, event->x, asks);
		break ;
	case KEYS_RELEASE:
		ui->drag = LAYOUT_NONE;
		break ;
	case KEYS_WHEEL_UP:
		on_wheel(ui, view, event, asks);
		break ;
	case KEYS_WHEEL_DOWN:
		on_wheel(ui, view, event, asks);
		break ;
	case KEYS_KIND_COUNT:
		break ;
	}
}

static void	on_key(t_ui *ui, const t_ui_view *view, uint32_t code,
				t_text *asks)
{
	bool	had_g;
	t_act	act;
	size_t	row;

	had_g = ui->has_pending_g;
	ui->has_pending_g = false;
	act = ACT_NONE;
	for (row = 0; row < sizeof(BINDS) / sizeof(BINDS[0]); row++)
	{
		if (BINDS[row].code == code)
			act = BINDS[row].act;
	}
	/* 1. with the keys on screen, a key only closes them */
	if (ui->shows_help && act != ACT_QUIT)
	{
		ui->shows_help = false;
		return ;
	}
	/* 2. "gg" is two keys: the first g only waits for the second */
	if (act == ACT_TOP && !had_g)
	{
		ui->has_pending_g = true;
		return ;
	}
	/* 3. 1-9 jump to that tenth of the track */
	if (code >= '1' && code <= '9' && !view->mpv->is_idle)
		mpv_ask(asks, MPV_ASK_SEEK_PERCENT, (code - '0') * 10.0);
	run(ui, view, act, asks);
}

static void	on_press(t_ui *ui, const t_ui_view *view,
				const t_keys_event *event, t_text *asks)
{
	t_layout_part	part;
	int32_t			index;

	if (ui->shows_help)
	{
		ui->shows_help = false;
		return ;
	}
	part = layout_hit(view->layout, event->x, event->y);
	/* 1. the bars: seek or set the volume here, and until the release */
	if (part == LAYOUT_BAR || part == LAYOUT_VOLBAR)
	{
		ui->drag = part;
		drag_to(ui, view, event->x, asks);
		return ;
	}
	/* 2. a list row: highlight it; twice in a moment plays it */
	if (part == LAYOUT_LIST)
	{
		index = ui->top + event->y - view->layout->part[LAYOUT_LIST].y;
		if (index >= (int32_t)view->mpv->queue_count)
			return ;
		ui->sel = index;
		ui->follows = false;
		if (ui->click_index == index
			&& view->now_ms - ui->click_ms < DOUBLE_CLICK_MS)
		{
			ui->click_index = -1;
			run(ui, view, ACT_PLAY, asks);
			return ;
		}
		ui->click_index = index;
		ui->click_ms = view->now_ms;
		return ;
	}
	/* 3. a button */
	run(ui, view, PART_ACTS[part], asks);
}

static void	on_wheel(t_ui *ui, const t_ui_view *view,
				const t_keys_event *event, t_text *asks)
{
	int32_t	sign;

	sign = 1;
	if (event->kind == KEYS_WHEEL_DOWN)
		sign = -1;
	if (layout_hit(view->layout, event->x, event->y) == LAYOUT_LIST)
	{
		/* ui_sync keeps top inside the queue */
		ui->top -= sign * WHEEL_ROWS;
		ui->follows = false;
		return ;
	}
	mpv_ask(asks, MPV_ASK_VOLUME_ADD, sign * WHEEL_VOLUME_PCT);
}

static void	run(t_ui *ui, const t_ui_view *view, t_act act, t_text *asks)
{
	const t_mpv	*mpv;
	int32_t		half;

	mpv = view->mpv;
	half = view->layout->part[LAYOUT_LIST].h / 2;
	if (half < 1)
		half = 1;
	switch (act)
	{
	case ACT_NONE:
		break ;
	case ACT_QUIT:
		ui->wants_quit = true;
		break ;
	case ACT_TOGGLE:
		toggle(ui, mpv, asks);
		break ;
	case ACT_BACK:
		if (!mpv->is_idle)
			mpv_ask(asks, MPV_ASK_SEEK, -SEEK_S);
		break ;
	case ACT_ON:
		if (!mpv->is_idle)
			mpv_ask(asks, MPV_ASK_SEEK, SEEK_S);
		break ;
	case ACT_BACK_FAR:
		if (!mpv->is_idle)
			mpv_ask(asks, MPV_ASK_SEEK, -SEEK_FAR_S);
		break ;
	case ACT_ON_FAR:
		if (!mpv->is_idle)
			mpv_ask(asks, MPV_ASK_SEEK, SEEK_FAR_S);
		break ;
	case ACT_RESTART:
		if (!mpv->is_idle)
			mpv_ask(asks, MPV_ASK_SEEK_START, 0);
		break ;
	case ACT_DOWN:
		move(ui, mpv, ui->sel + 1);
		break ;
	case ACT_UP:
		move(ui, mpv, ui->sel - 1);
		break ;
	case ACT_TOP:
		move(ui, mpv, 0);
		break ;
	case ACT_BOTTOM:
		move(ui, mpv, (int32_t)mpv->queue_count - 1);
		break ;
	case ACT_HALF_DOWN:
		move(ui, mpv, ui->sel + half);
		break ;
	case ACT_HALF_UP:
		move(ui, mpv, ui->sel - half);
		break ;
	case ACT_PLAY:
		if (mpv->queue_count > 0)
		{
			mpv_ask(asks, MPV_ASK_PLAY_INDEX, ui->sel);
			mpv_ask(asks, MPV_ASK_PLAY, 0);
		}
		break ;
	case ACT_NEXT:
		step(ui, view, 1, asks);
		break ;
	case ACT_PREV:
		step(ui, view, -1, asks);
		break ;
	case ACT_LOUDER:
		mpv_ask(asks, MPV_ASK_VOLUME_ADD, VOLUME_STEP_PCT);
		break ;
	case ACT_QUIETER:
		mpv_ask(asks, MPV_ASK_VOLUME_ADD, -VOLUME_STEP_PCT);
		break ;
	case ACT_MUTE:
		mpv_ask(asks, MPV_ASK_MUTE, 0);
		break ;
	case ACT_REPEAT:
		repeat(ui, view, asks);
		break ;
	case ACT_SHUFFLE:
		ui->is_shuffled = !ui->is_shuffled;
		ui->follows = true;
		if (ui->is_shuffled)
		{
			mpv_ask(asks, MPV_ASK_SHUFFLE, 0);
			say(ui, view->now_ms, "shuffle on");
		}
		else
		{
			mpv_ask(asks, MPV_ASK_UNSHUFFLE, 0);
			say(ui, view->now_ms, "shuffle off");
		}
		break ;
	case ACT_HELP:
		ui->shows_help = true;
		break ;
	case ACT_COUNT:
		break ;
	}
}

/* three cases: nothing loaded, stopped at the very end, or the usual */
static void	toggle(const t_ui *ui, const t_mpv *mpv, t_text *asks)
{
	if (mpv->is_idle && mpv->queue_count == 0)
		return ;
	if (mpv->is_idle)
	{
		mpv_ask(asks, MPV_ASK_PLAY_INDEX, ui->sel);
		mpv_ask(asks, MPV_ASK_PLAY, 0);
	}
	else if (mpv->is_at_end)
	{
		mpv_ask(asks, MPV_ASK_SEEK_START, 0);
		mpv_ask(asks, MPV_ASK_PLAY, 0);
	}
	else
		mpv_ask(asks, MPV_ASK_TOGGLE, 0);
}

/* next (by = 1) or previous (by = -1) track */
static void	step(t_ui *ui, const t_ui_view *view, int32_t by,
				t_text *asks)
{
	const t_mpv	*mpv;
	int32_t		last;

	mpv = view->mpv;
	last = (int32_t)mpv->queue_count - 1;
	if (mpv->queue_count == 0)
		return ;
	if (mpv->is_idle)
	{
		move(ui, mpv, ui->sel + by);
		run(ui, view, ACT_PLAY, asks);
	}
	else if (by > 0 && mpv->queue_cur >= last && !mpv->loops_queue)
		say(ui, view->now_ms, "last track");
	else if (by < 0 && mpv->queue_cur <= 0 && !mpv->loops_queue)
		mpv_ask(asks, MPV_ASK_SEEK_START, 0);
	else
	{
		if (by > 0)
			mpv_ask(asks, MPV_ASK_NEXT, 0);
		else
			mpv_ask(asks, MPV_ASK_PREV, 0);
		mpv_ask(asks, MPV_ASK_PLAY, 0);
	}
}

/* off, all, one, off */
static void	repeat(t_ui *ui, const t_ui_view *view, t_text *asks)
{
	const t_mpv	*mpv;

	mpv = view->mpv;
	if (mpv->loops_file)
	{
		mpv_ask(asks, MPV_ASK_LOOP_FILE, 0);
		mpv_ask(asks, MPV_ASK_LOOP_QUEUE, 0);
		say(ui, view->now_ms, "repeat off");
	}
	else if (mpv->loops_queue)
	{
		mpv_ask(asks, MPV_ASK_LOOP_FILE, 1);
		mpv_ask(asks, MPV_ASK_LOOP_QUEUE, 0);
		say(ui, view->now_ms, "repeat one");
	}
	else
	{
		mpv_ask(asks, MPV_ASK_LOOP_QUEUE, 1);
		say(ui, view->now_ms, "repeat all");
	}
}

static void	move(t_ui *ui, const t_mpv *mpv, int32_t to)
{
	if (to > (int32_t)mpv->queue_count - 1)
		to = (int32_t)mpv->queue_count - 1;
	if (to < 0)
		to = 0;
	ui->sel = to;
	ui->follows = true;
}

/* the bar being dragged follows the pointer's column, also past its
** ends: 0 % at the first cell, 100 % at the last */
static void	drag_to(const t_ui *ui, const t_ui_view *view, int32_t x,
				t_text *asks)
{
	t_box	bar;
	double	pct;

	if (ui->drag == LAYOUT_NONE)
		return ;
	assert((ui->drag == LAYOUT_BAR || ui->drag == LAYOUT_VOLBAR)
		&& "only the two bars drag");
	bar = view->layout->part[ui->drag];
	if (bar.w < 2)
		return ;
	pct = (x - bar.x) * 100.0 / (bar.w - 1);
	if (pct < 0)
		pct = 0;
	if (pct > 100)
		pct = 100;
	if (ui->drag == LAYOUT_VOLBAR)
		mpv_ask(asks, MPV_ASK_VOLUME_SET, pct + 0.5);
	else if (!view->mpv->is_idle)
		mpv_ask(asks, MPV_ASK_SEEK_PERCENT, pct);
}

static void	say(t_ui *ui, uint64_t now_ms, const char *text)
{
	snprintf(ui->toast, sizeof(ui->toast), "%s", text);
	ui->toast_until_ms = now_ms + TOAST_MS;
}
