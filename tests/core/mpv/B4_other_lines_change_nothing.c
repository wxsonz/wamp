/* tests/core/mpv/B4: shutdown and failed files are noted; everything
** else, JSON or not, is ignored. */
#include "tests/core/mpv/mpv_test.h"

int	main(void)
{
	t_mpv	*mpv;
	t_mpv	*before;

	mpv = mpv_test_new();
	before = mpv_test_new();
	mpv_apply(mpv, "{\"event\":\"end-file\",\"reason\":\"eof\"}");
	mpv_apply(mpv, "{\"event\":\"start-file\",\"playlist_entry_id\":2}");
	mpv_apply(mpv, "{\"request_id\":0,\"error\":\"success\"}");
	mpv_apply(mpv, "{\"event\":\"property-change\",\"name\":\"nope\","
		"\"data\":true}");
	mpv_apply(mpv, "");
	mpv_apply(mpv, "not json at all");
	mpv_apply(mpv, "{\"event\":\"property-change\",\"name\":\"pau");
	CHECK(memcmp(mpv, before, sizeof(*mpv)) == 0);
	mpv_apply(mpv, "{\"event\":\"end-file\",\"reason\":\"error\","
		"\"file_error\":\"unrecognized file format\"}");
	CHECK(mpv->error_count == 1);
	mpv_apply(mpv, "{\"event\":\"shutdown\"}");
	CHECK(mpv->is_gone);
	free(mpv);
	free(before);
	return (0);
}
