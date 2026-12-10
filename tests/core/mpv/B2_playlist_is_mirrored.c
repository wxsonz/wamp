/* tests/core/mpv/B2: the playlist becomes the shown queue, inside its
** limits. */
#include "core/text/text.h"
#include "tests/core/mpv/mpv_test.h"

#define HEAD "{\"event\":\"property-change\",\"id\":9,\"name\":\"playlist\"" \
	",\"data\":["

int	main(void)
{
	static char	line[600000];
	t_mpv		*mpv;
	t_text		t;
	uint64_t	hash;
	int			i;

	mpv = mpv_test_new();
	mpv_apply(mpv, HEAD "{\"filename\":\"/m/01 - a.b.flac\",\"id\":1},"
		"{\"filename\":\"/m/日本.ogg\",\"current\":true,\"playing\":true,"
		"\"id\":2},{\"filename\":\"plain\",\"id\":3}]}");
	CHECK(mpv->queue_count == 3 && mpv->queue_cur == 1);
	CHECK_TEXT(mpv->queue_name[0], "01 - a.b");
	CHECK_TEXT(mpv->queue_name[1], "日本");
	CHECK_TEXT(mpv->queue_name[2], "plain");
	/* the same files in another order: the same hash, a new current */
	hash = mpv->queue_set_hash;
	mpv_apply(mpv, HEAD "{\"filename\":\"plain\",\"current\":true},"
		"{\"filename\":\"/m/日本.ogg\"},{\"filename\":\"/m/01 - a.b.flac\"}]}");
	CHECK(mpv->queue_set_hash == hash && mpv->queue_cur == 0);
	mpv_apply(mpv, HEAD "{\"filename\":\"plain\"}]}");
	CHECK(mpv->queue_set_hash != hash && mpv->queue_cur == -1);
	/* more entries than the queue holds, each with a long name */
	t = text_init(line, sizeof(line));
	text_put(&t, HEAD);
	for (i = 0; i < QUEUE_CAP + 7; i++)
	{
		text_putf(&t, "%s{\"filename\":\"/m/%d ", i == 0 ? "" : ",", i);
		text_put_repeat(&t, "語", 60);
		text_put(&t, ".mp3\"}");
	}
	text_put(&t, "]}");
	CHECK(!t.full);
	mpv_apply(mpv, line);
	CHECK(mpv->queue_count == QUEUE_CAP && mpv->queue_dropped == 7);
	CHECK(strlen(mpv->queue_name[5]) < QUEUE_NAME_CAP);
	CHECK(text_width(mpv->queue_name[5]) % 2 == 0);
	CHECK(strstr(mpv->queue_name[5], "\xef\xbf\xbd") == NULL);
	mpv_apply(mpv, HEAD "]}");
	CHECK(mpv->queue_count == 0 && mpv->queue_dropped == 0);
	free(mpv);
	return (0);
}
