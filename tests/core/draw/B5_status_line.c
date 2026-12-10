/* tests/core/draw/B5: the line `ctl status` prints. */
#include "tests/core/draw/draw_test.h"

int	main(void)
{
	static t_draw_test	t;
	char				buf[1024];
	t_text				out;

	draw_test_init(&t, 92, 22);
	snprintf(t.mpv->title, MPV_TEXT_CAP, "Say \"hi\"");
	out = text_init(buf, sizeof(buf));
	draw_status(&out, t.mpv, false);
	CHECK_TEXT(buf, "playing\tSay \"hi\"\t0:12/0:40\tvol 50%\n");
	out = text_init(buf, sizeof(buf));
	draw_status(&out, t.mpv, true);
	CHECK_TEXT(buf, "{\"state\":\"playing\",\"title\":\"Say \\\"hi\\\"\","
		"\"artist\":\"The Sines\",\"album\":\"Scratch Album\","
		"\"path\":\"/m/02 - two.flac\",\"position_s\":12.000,"
		"\"duration_s\":40.000,\"volume_pct\":50,\"is_muted\":false,"
		"\"queue_index\":1,\"queue_count\":6}\n");
	t.mpv->is_paused = true;
	out = text_init(buf, sizeof(buf));
	draw_status(&out, t.mpv, false);
	CHECK(strncmp(buf, "paused\t", 7) == 0);
	t.mpv->is_idle = true;
	out = text_init(buf, sizeof(buf));
	draw_status(&out, t.mpv, false);
	CHECK_TEXT(buf, "stopped\n");
	out = text_init(buf, sizeof(buf));
	draw_status(&out, t.mpv, true);
	CHECK(strncmp(buf, "{\"state\":\"stopped\",\"title\":\"\",", 30) == 0);
	free(t.mpv);
	return (0);
}
