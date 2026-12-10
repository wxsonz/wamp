/* tests/core/mpv/B1: each property-change line lands in its field. */
#include "tests/core/mpv/mpv_test.h"

#define CHANGE(name, data) \
	"{\"event\":\"property-change\",\"id\":1,\"name\":\"" name "\"" data "}"

int	main(void)
{
	t_mpv	*mpv;

	mpv = mpv_test_new();
	CHECK(mpv->is_idle && mpv->queue_cur == -1);
	mpv_apply(mpv, CHANGE("idle-active", ",\"data\":false"));
	mpv_apply(mpv, CHANGE("pause", ",\"data\":true"));
	mpv_apply(mpv, CHANGE("duration", ",\"data\":40.500000"));
	mpv_apply(mpv, CHANGE("volume", ",\"data\":49.600000"));
	mpv_apply(mpv, CHANGE("mute", ",\"data\":true"));
	mpv_apply(mpv, CHANGE("media-title", ",\"data\":\"Test \\\"1\\\"\""));
	mpv_apply(mpv, CHANGE("metadata/by-key/artist", ",\"data\":\"ไทย\""));
	mpv_apply(mpv, CHANGE("metadata/by-key/album", ",\"data\":\"Al\""));
	mpv_apply(mpv, CHANGE("metadata/by-key/date", ",\"data\":\"2026\""));
	mpv_apply(mpv, CHANGE("loop-file", ",\"data\":\"inf\""));
	mpv_apply(mpv, CHANGE("loop-playlist", ",\"data\":false"));
	mpv_apply(mpv, CHANGE("eof-reached", ",\"data\":true"));
	mpv_apply(mpv, CHANGE("audio-codec-name", ",\"data\":\"flac\""));
	mpv_apply(mpv, CHANGE("audio-params/samplerate", ",\"data\":44100"));
	mpv_apply(mpv, CHANGE("audio-bitrate", ",\"data\":123456"));
	CHECK(!mpv->is_idle && mpv->is_paused && mpv->is_muted);
	CHECK(mpv->duration_s == 40.5 && mpv->volume_pct == 50);
	CHECK_TEXT(mpv->title, "Test \"1\"");
	CHECK_TEXT(mpv->artist, "ไทย");
	CHECK_TEXT(mpv->album, "Al");
	CHECK_TEXT(mpv->date, "2026");
	CHECK(mpv->loops_file && !mpv->loops_queue && mpv->is_at_end);
	CHECK_TEXT(mpv->codec, "flac");
	CHECK(mpv->samplerate_hz == 44100 && mpv->bitrate_bps == 123456);
	/* the answer to MPV_ASK_POS, then a new path puts it back to 0 */
	mpv_apply(mpv, "{\"data\":12.250000,\"request_id\":1,"
		"\"error\":\"success\"}");
	CHECK(mpv->pos_s == 12.25);
	mpv_apply(mpv, "{\"data\":99.0,\"request_id\":7,\"error\":\"success\"}");
	CHECK(mpv->pos_s == 12.25);
	mpv_apply(mpv, CHANGE("path", ",\"data\":\"/m/a.flac\""));
	CHECK_TEXT(mpv->path, "/m/a.flac");
	CHECK(mpv->pos_s == 0);
	/* no data: the property went away */
	mpv_apply(mpv, CHANGE("duration", ""));
	mpv_apply(mpv, CHANGE("metadata/by-key/artist", ""));
	mpv_apply(mpv, CHANGE("loop-file", ",\"data\":\"no\""));
	CHECK(mpv->duration_s == 0);
	CHECK_TEXT(mpv->artist, "");
	CHECK(!mpv->loops_file);
	free(mpv);
	return (0);
}
