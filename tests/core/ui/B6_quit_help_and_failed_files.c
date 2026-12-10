/* tests/core/ui/B6: leaving, the keys on screen, and a file mpv could
** not play. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;
	t_box		b;

	ui_test_init(&t);
	ui_test_key(&t, '?');
	CHECK(t.ui.shows_help);
	/* a key that would do something only closes the keys */
	ui_test_key(&t, ' ');
	CHECK(!t.ui.shows_help);
	CHECK_TEXT(t.buf, "");
	b = t.layout.part[LAYOUT_HINT];
	ui_test_mouse(&t, KEYS_PRESS, b.x + 2, b.y);
	CHECK(t.ui.shows_help);
	b = t.layout.part[LAYOUT_TOGGLE];
	ui_test_mouse(&t, KEYS_PRESS, b.x, b.y);
	CHECK(!t.ui.shows_help);
	CHECK_TEXT(t.buf, "");
	t.mpv->error_count = 1;
	ui_sync(&t.ui, &t.view);
	CHECK_TEXT(t.ui.toast, "can't play that file");
	CHECK(!t.ui.wants_quit);
	ui_test_key(&t, '?');
	ui_test_key(&t, 'q');
	CHECK(t.ui.wants_quit);
	t.ui.wants_quit = false;
	ui_test_key(&t, 0x03);
	CHECK(t.ui.wants_quit);
	free(t.mpv);
	return (0);
}
