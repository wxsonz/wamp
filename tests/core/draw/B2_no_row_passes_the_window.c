/* tests/core/draw/B2: every size, with names that are long, wide and
** broken: nothing is written outside the window. */
#include "tests/core/draw/draw_test.h"

int	main(void)
{
	static t_draw_test	t;
	char				row[1024];
	int32_t				cols;
	int32_t				rows;
	int					pass;
	size_t				i;

	draw_test_init(&t, 92, 22);
	for (i = 0; i < MPV_TEXT_CAP - 4; i += 3)
		memcpy(t.mpv->title + i, "語", 4);
	snprintf(t.mpv->artist, MPV_TEXT_CAP, "ที่\xff\xe3\x81 broken\tand long"
		" enough to pass any window that this test will ever try, twice"
		" over, so that it has to be cut somewhere along the way");
	for (i = 0; i < QUEUE_NAME_CAP - 4; i += 3)
		memcpy(t.mpv->queue_name[0] + i, "語", 4);
	t.mpv->duration_s = 40000;
	t.mpv->pos_s = 39999;
	t.mpv->volume_pct = 130;
	t.place.duration_s = t.mpv->duration_s;
	t.ui.toast_until_ms = 5000;
	memset(t.ui.toast, 'w', UI_TOAST_CAP - 1);
	for (cols = 1; cols <= 100; cols++)
	{
		for (rows = 1; rows <= 30; rows++)
		{
			for (pass = 0; pass < 4; pass++)
			{
				t.place.cols = cols;
				t.place.rows = rows;
				t.ui.shows_help = (pass & 1) != 0;
				t.in.now_ms = 1000 + 9000 * (uint64_t)(pass >> 1);
				if (draw_test_render(&t, ' ') != 0)
				{
					fprintf(stderr, "at %dx%d pass %d\n", cols, rows, pass);
					return (1);
				}
			}
		}
	}
	t.place.cols = 10;
	t.place.rows = 2;
	CHECK(draw_test_render(&t, '#') == 0);
	CHECK_TEXT(screen_row(&t.screen, 1, row, sizeof(row)), "too small");
	CHECK_TEXT(screen_row(&t.screen, 2, row, sizeof(row)), "");
	free(t.mpv);
	return (0);
}
