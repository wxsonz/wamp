/* tests/core/ui/B2: vim moves change the highlight only; Enter plays
** it; a new track pulls the highlight along. */
#include "tests/core/ui/ui_test.h"

int	main(void)
{
	t_ui_test	t;
	int32_t		rows;

	ui_test_init(&t);
	rows = t.layout.part[LAYOUT_LIST].h;
	CHECK(rows == 11);
	ui_test_key(&t, 'j');
	ui_test_key(&t, 'j');
	ui_test_key(&t, KEYS_DOWN);
	ui_test_key(&t, 'k');
	CHECK(t.ui.sel == 2 && t.ui.top == 0);
	CHECK_TEXT(t.buf, "");
	ui_test_key(&t, '\r');
	CHECK_TEXT(t.buf, ASK("\"playlist-play-index\",2")
		ASK("\"set_property\",\"pause\",false"));
	ui_test_key(&t, 'G');
	CHECK(t.ui.sel == 29 && t.ui.top == 30 - rows);
	ui_test_key(&t, 'j');
	CHECK(t.ui.sel == 29);
	/* one g waits; another key forgets it; two go to the top */
	ui_test_key(&t, 'g');
	CHECK(t.ui.sel == 29);
	ui_test_key(&t, 'k');
	CHECK(t.ui.sel == 28);
	ui_test_key(&t, 'g');
	ui_test_key(&t, 'g');
	CHECK(t.ui.sel == 0 && t.ui.top == 0);
	ui_test_key(&t, 'k');
	CHECK(t.ui.sel == 0);
	ui_test_key(&t, 0x04);
	CHECK(t.ui.sel == rows / 2);
	ui_test_key(&t, KEYS_PAGE_DOWN);
	ui_test_key(&t, KEYS_PAGE_DOWN);
	CHECK(t.ui.sel == 3 * (rows / 2) && t.ui.top == t.ui.sel - rows + 1);
	ui_test_key(&t, 0x15);
	CHECK(t.ui.sel == 2 * (rows / 2));
	/* mpv moved on to track 25 */
	t.mpv->queue_cur = 25;
	ui_sync(&t.ui, &t.view);
	CHECK(t.ui.sel == 25 && t.ui.top == 25 - rows + 1);
	/* the queue shrank under the highlight */
	t.mpv->queue_count = 3;
	t.mpv->queue_cur = 1;
	ui_sync(&t.ui, &t.view);
	CHECK(t.ui.sel == 1 && t.ui.top == 0);
	free(t.mpv);
	return (0);
}
