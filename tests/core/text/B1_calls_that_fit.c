/* tests/core/text/B1: appends that fit come out in order. */
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char	buf[64];
	t_text	t;

	t = text_init(buf, sizeof(buf));
	text_put(&t, "ab");
	text_putn(&t, "cdef", 2);
	text_putf(&t, "%s=%d", "n", 3);
	text_put_cp(&t, 0xe17);
	text_put_repeat(&t, "-", 3);
	text_put_repeat(&t, "x", 0);
	CHECK_TEXT(t.data, "abcdn=3ท---");
	CHECK(t.len == strlen(t.data));
	CHECK(!t.full);
	return (0);
}
