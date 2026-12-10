/* tests/core/mpv/B5: synced once mpv has answered every observe line. */
#include "core/text/text.h"
#include "tests/core/mpv/mpv_test.h"

int	main(void)
{
	char	asks[4096];
	char	name[64];
	char	reply[256];
	char	*line;
	char	*end;
	t_text	t;
	t_mpv	*mpv;

	mpv = mpv_test_new();
	t = text_init(asks, sizeof(asks));
	mpv_ask_observe(&t);
	CHECK(!t.full && t.len > 0);
	/* answer each observe line the way mpv does: one change each */
	line = asks;
	while (*line != '\0')
	{
		CHECK(!mpv_is_synced(mpv));
		end = strchr(line, '\n');
		CHECK(end != NULL);
		*end = '\0';
		CHECK(sscanf(line, "{\"command\":[\"observe_property\",%*d,\"%63[^\"]",
				name) == 1);
		snprintf(reply, sizeof(reply),
			"{\"event\":\"property-change\",\"name\":\"%s\"}", name);
		mpv_apply(mpv, reply);
		line = end + 1;
	}
	CHECK(mpv_is_synced(mpv));
	free(mpv);
	return (0);
}
