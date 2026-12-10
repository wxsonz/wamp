/* tests/core/mpv/B3: the lines mpv is sent, byte for byte. */
#include "core/text/text.h"
#include "tests/core/mpv/mpv_test.h"

int	main(void)
{
	char	buf[1024];
	t_text	t;

	t = text_init(buf, sizeof(buf));
	mpv_ask(&t, MPV_ASK_TOGGLE, 0);
	mpv_ask(&t, MPV_ASK_SEEK, -5);
	mpv_ask(&t, MPV_ASK_SEEK_PERCENT, 42.5);
	mpv_ask(&t, MPV_ASK_VOLUME_ADD, -5);
	mpv_ask(&t, MPV_ASK_VOLUME_SET, 70);
	mpv_ask(&t, MPV_ASK_PLAY_INDEX, 3);
	mpv_ask(&t, MPV_ASK_LOOP_FILE, 1);
	mpv_ask(&t, MPV_ASK_LOOP_QUEUE, 0);
	mpv_ask(&t, MPV_ASK_POS, 0);
	CHECK_TEXT(buf, "{\"command\":[\"cycle\",\"pause\"]}\n"
		"{\"command\":[\"seek\",-5.000,\"relative\"]}\n"
		"{\"command\":[\"seek\",42.500,\"absolute-percent\"]}\n"
		"{\"command\":[\"add\",\"volume\",-5]}\n"
		"{\"command\":[\"set_property\",\"volume\",70]}\n"
		"{\"command\":[\"playlist-play-index\",3]}\n"
		"{\"command\":[\"set_property\",\"loop-file\",\"inf\"]}\n"
		"{\"command\":[\"set_property\",\"loop-playlist\",\"no\"]}\n"
		"{\"command\":[\"get_property\",\"time-pos\"],\"request_id\":1}\n");
	t = text_init(buf, sizeof(buf));
	mpv_ask_load(&t, "/run/q \"1\".m3u", 4);
	CHECK_TEXT(buf, "{\"command\":[\"set_property\",\"playlist-start\",4]}\n"
		"{\"command\":[\"loadlist\",\"/run/q \\\"1\\\".m3u\","
		"\"replace\"]}\n"
		"{\"command\":[\"set_property\",\"pause\",false]}\n");
	return (0);
}
