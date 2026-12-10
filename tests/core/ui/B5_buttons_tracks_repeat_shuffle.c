/* tests/core/ui/B5: buttons do what their keys do; the ends of the
** queue, the repeat cycle and the shuffle mark. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;
	t_box		b;

	ui_test_init(&t);
	b = t.layout.part[LAYOUT_TOGGLE];
	ui_test_mouse(&t, KEYS_PRESS, b.x + 1, b.y);
	CHECK_TEXT(t.buf, ASK("\"cycle\",\"pause\""));
	b = t.layout.part[LAYOUT_MUTE];
	ui_test_mouse(&t, KEYS_PRESS, b.x, b.y);
	CHECK_TEXT(t.buf, ASK("\"cycle\",\"mute\""));
	ui_test_key(&t, 'm');
	CHECK_TEXT(t.buf, ASK("\"cycle\",\"mute\""));
	ui_test_key(&t, '+');
	CHECK_TEXT(t.buf, ASK("\"add\",\"volume\",5"));
	ui_test_key(&t, '-');
	CHECK_TEXT(t.buf, ASK("\"add\",\"volume\",-5"));
	/* the first track: previous goes back to its start */
	ui_test_key(&t, 'N');
	CHECK_TEXT(t.buf, ASK("\"seek\",0,\"absolute\""));
	b = t.layout.part[LAYOUT_NEXT];
	ui_test_mouse(&t, KEYS_PRESS, b.x, b.y);
	CHECK_TEXT(t.buf, ASK("\"playlist-next\"")
		ASK("\"set_property\",\"pause\",false"));
	t.mpv->queue_cur = 29;
	ui_test_key(&t, 'n');
	CHECK_TEXT(t.buf, "");
	CHECK_TEXT(t.ui.toast, "last track");
	CHECK(t.ui.toast_until_ms > t.view.now_ms);
	ui_test_key(&t, 'N');
	CHECK_TEXT(t.buf, ASK("\"playlist-prev\"")
		ASK("\"set_property\",\"pause\",false"));
	/* repeat: off, all, one, off */
	ui_test_key(&t, 'r');
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"loop-playlist\",\"inf\""));
	t.mpv->loops_queue = true;
	ui_test_key(&t, 'n');
	CHECK_TEXT(t.buf, ASK("\"playlist-next\"")
		ASK("\"set_property\",\"pause\",false"));
	ui_test_key(&t, 'r');
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"loop-file\",\"inf\"")
		ASK("\"set_property\",\"loop-playlist\",\"no\""));
	t.mpv->loops_queue = false;
	t.mpv->loops_file = true;
	ui_test_key(&t, 'r');
	CHECK_TEXT(t.buf, ASK("\"set_property\",\"loop-file\",\"no\"")
		ASK("\"set_property\",\"loop-playlist\",\"no\""));
	CHECK_TEXT(t.ui.toast, "repeat off");
	/* shuffle: on, off; other files in the queue take the mark away */
	ui_test_key(&t, 's');
	CHECK_TEXT(t.buf, ASK("\"playlist-shuffle\""));
	CHECK(t.ui.is_shuffled);
	ui_test_key(&t, 's');
	CHECK_TEXT(t.buf, ASK("\"playlist-unshuffle\""));
	CHECK(!t.ui.is_shuffled);
	ui_test_key(&t, 's');
	t.mpv->queue_set_hash = 2;
	ui_sync(&t.ui, &t.view);
	CHECK(!t.ui.is_shuffled);
	free(t.mpv);
	return (0);
}
