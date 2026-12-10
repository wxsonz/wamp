/* tests/core/ui/B1: space means "go on" whatever state mpv is in. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;

	ui_test_init(&t);
	ui_test_key(&t, ' ');
	CHECK_TEXT(t.buf, ASK("\"cycle\",\"pause\""));
	ui_test_key(&t, 'p');
	CHECK_TEXT(t.buf, ASK("\"cycle\",\"pause\""));
	t.mpv->is_at_end = true;
	ui_test_key(&t, ' ');
	CHECK_TEXT(t.buf, ASK("\"seek\",0,\"absolute\"")
		ASK("\"set_property\",\"pause\",false"));
	t.mpv->is_at_end = false;
	t.mpv->is_idle = true;
	t.mpv->queue_cur = -1;
	t.ui.sel = 4;
	ui_test_key(&t, ' ');
	CHECK_TEXT(t.buf, ASK("\"playlist-play-index\",4")
		ASK("\"set_property\",\"pause\",false"));
	/* nothing loaded: there is nowhere to seek */
	ui_test_key(&t, 'l');
	CHECK_TEXT(t.buf, "");
	ui_test_key(&t, '5');
	CHECK_TEXT(t.buf, "");
	ui_test_key(&t, '0');
	CHECK_TEXT(t.buf, "");
	t.mpv->queue_count = 0;
	ui_test_key(&t, ' ');
	CHECK_TEXT(t.buf, "");
	t.mpv->is_idle = false;
	ui_test_key(&t, 'l');
	CHECK_TEXT(t.buf, ASK("\"seek\",5.000,\"relative\""));
	ui_test_key(&t, 'H');
	CHECK_TEXT(t.buf, ASK("\"seek\",-30.000,\"relative\""));
	ui_test_key(&t, KEYS_SHIFT_RIGHT);
	CHECK_TEXT(t.buf, ASK("\"seek\",30.000,\"relative\""));
	ui_test_key(&t, '3');
	CHECK_TEXT(t.buf, ASK("\"seek\",30.000,\"absolute-percent\""));
	ui_test_key(&t, '0');
	CHECK_TEXT(t.buf, ASK("\"seek\",0,\"absolute\""));
	free(t.mpv);
	return (0);
}
