/* tests/core/draw/B1: a frame read back from the screen. */
#include "tests/core/draw/draw_test.h"

int	main(void)
{
	static t_draw_test	t;
	char				row[1024];
	const t_layout		*l;
	t_box				b;

	draw_test_init(&t, 92, 22);
	CHECK(draw_test_render(&t, ' ') == 0);
	l = &t.layout;
	CHECK_TEXT(t.screen.title, "wamp — Test Tone 2");
	/* the info block starts where the layout put it */
	CHECK(t.screen.cell[l->info.y][l->info.x] == 'T');
	CHECK(strstr(screen_row(&t.screen, l->info.y, row, sizeof(row)),
			"Test Tone 2") != NULL);
	CHECK(strstr(screen_row(&t.screen, l->info.y + 1, row, sizeof(row)),
			"The Sines") != NULL);
	CHECK(strstr(screen_row(&t.screen, l->info.y + 2, row, sizeof(row)),
			"Scratch Album · 2026") != NULL);
	CHECK(strstr(screen_row(&t.screen, l->info.y + 3, row, sizeof(row)),
			"flac · 44.1 kHz · 123 kbps") != NULL);
	CHECK(strstr(screen_row(&t.screen, l->head.y, row, sizeof(row)),
			"queue 2/6") != NULL);
	/* the list: the playing row carries the mark, the others don't */
	b = l->part[LAYOUT_LIST];
	CHECK(strstr(screen_row(&t.screen, b.y, row, sizeof(row)),
			"   1  01 - one") != NULL);
	CHECK(strstr(screen_row(&t.screen, b.y + 1, row, sizeof(row)),
			" ▸ 2  02 - two") != NULL);
	CHECK(strstr(screen_row(&t.screen, b.y + 5, row, sizeof(row)),
			"   6  10 - 日本語 ไทย") != NULL);
	/* 12 s of 40 on a 76-cell bar: the knob is 23 cells in */
	b = l->part[LAYOUT_BAR];
	screen_row(&t.screen, b.y, row, sizeof(row));
	CHECK(strstr(row, "0:12") != NULL && strstr(row, "0:40") != NULL);
	CHECK(t.screen.cell[b.y][b.x + 23] == 0x25cf);
	CHECK(t.screen.cell[b.y][b.x + 22] == 0x2501);
	CHECK(t.screen.cell[b.y][b.x + 24] == 0x2500);
	b = l->part[LAYOUT_TOGGLE];
	screen_row(&t.screen, b.y, row, sizeof(row));
	CHECK(strstr(row, " ◂◂   ▮▮   ▸▸    shuffle   repeat off") != NULL);
	CHECK(strstr(row, "vol ━━━━━─────  50%") != NULL);
	CHECK(t.screen.cell[b.y][l->part[LAYOUT_SHUFFLE].x] == 's');
	CHECK(t.screen.cell[b.y][l->part[LAYOUT_REPEAT].x] == 'r');
	CHECK(t.screen.cell[b.y][l->part[LAYOUT_MUTE].x + 3] == '%');
	CHECK(strstr(screen_row(&t.screen, l->part[LAYOUT_HINT].y, row,
				sizeof(row)), "? keys · q quit") != NULL);
	/* paused, muted, repeating one, and a title that is the file name */
	t.mpv->is_paused = true;
	t.mpv->is_muted = true;
	t.mpv->loops_file = true;
	snprintf(t.mpv->title, MPV_TEXT_CAP, "02 - two.flac");
	CHECK(draw_test_render(&t, ' ') == 0);
	screen_row(&t.screen, b.y, row, sizeof(row));
	CHECK(strstr(row, " ▶ ") != NULL && strstr(row, "repeat one") != NULL);
	CHECK(strstr(row, "mute") != NULL);
	CHECK_TEXT(t.screen.title, "wamp — 02 - two");
	/* nothing loaded */
	t.mpv->is_idle = true;
	CHECK(draw_test_render(&t, ' ') == 0);
	CHECK(strstr(screen_row(&t.screen, l->info.y, row, sizeof(row)),
			"nothing playing") != NULL);
	CHECK(strstr(screen_row(&t.screen, l->part[LAYOUT_BAR].y, row,
				sizeof(row)), "0:00") != NULL);
	CHECK_TEXT(t.screen.title, "wamp");
	free(t.mpv);
	return (0);
}
