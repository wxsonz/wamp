/* tests/core/keys/B1: letters by code point, the other keys by name. */
#include "core/keys/keys.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char	bytes[] = "qท\033[A\033OB\033[1;2C\033[1;2D"
		"\033[5~\033[6~\033[H\033[4~\033[2~\033[99z ";
	static const uint32_t	want[] = {'q', 0x0e17, KEYS_UP, KEYS_DOWN,
		KEYS_SHIFT_RIGHT, KEYS_SHIFT_LEFT, KEYS_PAGE_UP, KEYS_PAGE_DOWN,
		KEYS_HOME, KEYS_END, ' '};
	t_keys				keys;
	t_keys_out			out;
	size_t				i;

	memset(&keys, 0, sizeof(keys));
	keys_parse(&keys, bytes, sizeof(bytes) - 1, &out);
	CHECK(out.count == sizeof(want) / sizeof(want[0]));
	for (i = 0; i < out.count; i++)
	{
		CHECK(out.event[i].kind == KEYS_KEY);
		CHECK(out.event[i].code == want[i]);
	}
	keys_parse(&keys, "\033", 1, &out);
	CHECK(out.count == 1);
	CHECK(out.event[0].code == 0x1b);
	CHECK(keys.pending_len == 0);
	return (0);
}
