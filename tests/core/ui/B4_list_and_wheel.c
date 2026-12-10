/* tests/core/ui/B4: one press highlights a row, two play it; the wheel
** scrolls the list or turns the volume. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;
	t_box		list;

	ui_test_init(&t);
	list = t.layout.part[LAYOUT_LIST];
	ui_test_mouse(&t, KEYS_PRESS, list.x + 4, list.y + 3);
	CHECK(t.ui.sel == 3);
	CHECK_TEXT(t.buf, "");
	t.view.now_ms += 200;
	ui_test_mouse(&t, KEYS_PRESS, list.x + 9, list.y + 3);
	CHECK_TEXT(t.buf, ASK("\"playlist-play-index\",3")
		ASK("\"set_property\",\"pause\",false"));
	/* too slow, or another row: only the highlight */
	ui_test_mouse(&t, KEYS_PRESS, list.x, list.y + 5);
	t.view.now_ms += 451;
	ui_test_mouse(&t, KEYS_PRESS, list.x, list.y + 5);
	CHECK_TEXT(t.buf, "");
	t.view.now_ms += 100;
	ui_test_mouse(&t, KEYS_PRESS, list.x, list.y + 6);
	CHECK_TEXT(t.buf, "");
	CHECK(t.ui.sel == 6);
	ui_test_mouse(&t, KEYS_WHEEL_DOWN, list.x, list.y);
	CHECK(t.ui.top == 2 && t.ui.sel == 6);
	CHECK_TEXT(t.buf, "");
	ui_test_mouse(&t, KEYS_PRESS, list.x, list.y);
	CHECK(t.ui.sel == 2);
	ui_test_mouse(&t, KEYS_WHEEL_UP, list.x, list.y);
	ui_test_mouse(&t, KEYS_WHEEL_UP, list.x, list.y);
	CHECK(t.ui.top == 0);
	ui_test_mouse(&t, KEYS_WHEEL_UP, 3, 3);
	CHECK_TEXT(t.buf, ASK("\"add\",\"volume\",2"));
	ui_test_mouse(&t, KEYS_WHEEL_DOWN, 3, 3);
	CHECK_TEXT(t.buf, ASK("\"add\",\"volume\",-2"));
	/* a row past the end of a short queue is nothing */
	t.mpv->queue_count = 2;
	ui_sync(&t.ui, &t.view);
	ui_test_mouse(&t, KEYS_PRESS, list.x, list.y + 4);
	CHECK(t.ui.sel <= 1);
	free(t.mpv);
	return (0);
}
