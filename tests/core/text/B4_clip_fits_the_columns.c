/* tests/core/text/B4: clipped text never passes its columns. */
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char	buf[64];
	t_text	t;

	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "hello", 5) == 5);
	CHECK_TEXT(t.data, "hello");
	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "hello", 4) == 4);
	CHECK_TEXT(t.data, "hel…");
	/* a wide letter that would straddle the edge is left out */
	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "日本語", 4) == 3);
	CHECK_TEXT(t.data, "日…");
	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "a\tb\x7f", 9) == 4);
	CHECK_TEXT(t.data, "a b ");
	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "a\xff" "b\xe3\x81", 9) == 4);
	CHECK_TEXT(t.data, "a\xef\xbf\xbd" "b\xef\xbf\xbd");
	t = text_init(buf, sizeof(buf));
	CHECK(text_put_clip(&t, "abc", 0) == 0);
	CHECK(text_put_clip(&t, "abc", -3) == 0);
	CHECK_TEXT(t.data, "");
	return (0);
}
