/* tests/core/ui/ui_test.h: a player to press keys on: mpv's mirror with
** a queue of 30, a 92x22 layout, and the asks the last event wrote. */
#ifndef UI_TEST_H
# define UI_TEST_H

# include <stdlib.h>
# include "core/layout/layout.h"
# include "core/mpv/mpv.h"
# include "core/text/text.h"
# include "core/ui/ui.h"
# include "tests/lib/wtest.h"

# define ASK(words) "{\"command\":[" words "]}\n"

typedef struct s_ui_test
{
	t_mpv		*mpv;
	t_layout	layout;
	t_ui		ui;
	t_ui_view	view;
	t_text		asks;
	char		buf[1024];
}	t_ui_test;

static inline void	ui_test_init(t_ui_test *t)
{
	t_layout_in	in;

	t->mpv = malloc(sizeof(*t->mpv));
	if (t->mpv == NULL)
		exit(1);
	mpv_init(t->mpv);
	t->mpv->is_idle = false;
	t->mpv->queue_count = 30;
	t->mpv->queue_cur = 0;
	t->mpv->queue_set_hash = 1;
	t->mpv->duration_s = 200;
	memset(&in, 0, sizeof(in));
	in.cols = 92;
	in.rows = 22;
	in.has_cover = true;
	in.has_queue = true;
	layout_place(&t->layout, &in);
	ui_init(&t->ui);
	t->view.mpv = t->mpv;
	t->view.layout = &t->layout;
	t->view.now_ms = 1000;
	ui_sync(&t->ui, &t->view);
}

/* send one event; the asks it wrote are in t->buf afterwards */
static inline void	ui_test_send(t_ui_test *t, t_keys_kind kind,
						uint32_t code, int32_t x)
{
	t_keys_event	event;

	event.kind = kind;
	event.code = code;
	event.x = x;
	event.y = (int32_t)code;
	t->asks = text_init(t->buf, sizeof(t->buf));
	ui_event(&t->ui, &t->view, &event, &t->asks);
	ui_sync(&t->ui, &t->view);
}

static inline void	ui_test_key(t_ui_test *t, uint32_t code)
{
	ui_test_send(t, KEYS_KEY, code, 0);
}

/* a mouse event at cell x, y */
static inline void	ui_test_mouse(t_ui_test *t, t_keys_kind kind,
						int32_t x, int32_t y)
{
	ui_test_send(t, kind, (uint32_t)y, x);
}

#endif
