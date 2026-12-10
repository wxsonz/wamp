/* tests/core/draw/B4: the keys in place of the body; the toast in
** place of the hint while it lasts. */
#include "tests/core/draw/draw_test.h"

int	main(void)
{
	static t_draw_test	t;
	char				row[1024];
	int32_t				hint_y;

	draw_test_init(&t, 92, 22);
	t.ui.shows_help = true;
	CHECK(draw_test_render(&t, ' ') == 0);
	CHECK(t.layout.help.w > 0);
	CHECK_TEXT(screen_row(&t.screen, t.layout.help.y, row, sizeof(row)),
		"  space  p      play / pause");
	CHECK(strstr(screen_row(&t.screen, t.layout.help.y + 11, row,
				sizeof(row)), "quit") != NULL);
	t.ui.shows_help = false;
	hint_y = t.layout.part[LAYOUT_HINT].y;
	snprintf(t.ui.toast, UI_TOAST_CAP, "repeat all");
	t.ui.toast_until_ms = 2600;
	CHECK(draw_test_render(&t, ' ') == 0);
	CHECK_TEXT(screen_row(&t.screen, hint_y, row, sizeof(row)),
		"  repeat all");
	t.in.now_ms = 2600;
	CHECK(draw_test_render(&t, ' ') == 0);
	CHECK(strstr(screen_row(&t.screen, hint_y, row, sizeof(row)),
			"space pause") != NULL);
	free(t.mpv);
	return (0);
}
