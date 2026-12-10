/* tests/core/ui/B3: the bars take a press and a drag, and let go. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;
	t_box		bar;
	t_box		vol;

	ui_test_init(&t);
	bar = t.layout.part[LAYOUT_BAR];
	vol = t.layout.part[LAYOUT_VOLBAR];
	ui_test_mouse(&t, KEYS_PRESS, bar.x, bar.y);
	CHECK_TEXT(t.buf, ASK("\"seek\",0.000,\"absolute-percent\""));
	ui_test_mouse(&t, KEYS_DRAG, bar.x + bar.w - 1, bar.y);
	CHECK_TEXT(t.buf, ASK("\"seek\",100.000,\"absolute-percent\""));
	ui_test_mouse(&t, KEYS_DRAG, bar.x + bar.w + 30, bar.y - 5);
	CHECK_TEXT(t.buf, ASK("\"seek\",100.000,\"absolute-percent\""));
	ui_test_mouse(&t, KEYS_DRAG, 1, bar.y);
	CHECK_TEXT(t.buf, ASK("\"seek\",0.000,\"absolute-percent\""));
	ui_test_mouse(&t, KEYS_RELEASE, 1, bar.y);
	ui_test_mouse(&t, KEYS_DRAG, bar.x + 10, bar.y);
	CHECK_TEXT(t.buf, "");
	ui_test_mouse(&t, KEYS_PRESS, bar.x + 15, bar.y);
	CHECK_TEXT(t.buf, ASK("\"seek\",20.000,\"absolute-percent\""));
	ui_test_mouse(&t, KEYS_RELEASE, bar.x + 15, bar.y);
	CHECK(vol.w == 10);
	ui_test_mouse(&t, KEYS_PRESS, vol.x + 9, vol.y);
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"volume\",100"));
	ui_test_mouse(&t, KEYS_DRAG, vol.x + 3, vol.y);
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"volume\",33"));
	ui_test_mouse(&t, KEYS_DRAG, vol.x - 20, vol.y);
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"volume\",0"));
	ui_test_mouse(&t, KEYS_RELEASE, vol.x, vol.y);
	/* the volume can be set with nothing loaded; the place cannot */
	t.mpv->is_idle = true;
	ui_test_mouse(&t, KEYS_PRESS, bar.x + 15, bar.y);
	CHECK_TEXT(t.buf, "");
	free(t.mpv);
	return (0);
}
