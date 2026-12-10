/* tests/core/text/B5: a JSON string mpv can read back. */
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char	buf[64];
	t_text	t;

	t = text_init(buf, sizeof(buf));
	text_put_json(&t, "/m/a \"b\" \\ c\n日.flac");
	CHECK_TEXT(t.data, "\"/m/a \\\"b\\\" \\\\ c\\u000a日.flac\"");
	return (0);
}
