/* tests/core/text/B2: an append that doesn't fit keeps what fits and
** the text stays full. */
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char	buf[6];
	t_text	t;

	t = text_init(buf, sizeof(buf));
	text_put(&t, "abc");
	text_put(&t, "defgh");
	CHECK_TEXT(t.data, "abcde");
	CHECK(t.full);
	text_put(&t, "z");
	text_putf(&t, "%d", 12345);
	CHECK_TEXT(t.data, "abcde");
	CHECK(t.len == 5);
	t = text_init(buf, sizeof(buf));
	text_putf(&t, "%d", 1234567);
	CHECK_TEXT(t.data, "12345");
	CHECK(t.full);
	return (0);
}
