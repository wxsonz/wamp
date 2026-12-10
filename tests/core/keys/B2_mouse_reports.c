/* tests/core/keys/B2: SGR mouse reports become press, drag, release
** and wheel events with their cell. */
#include "core/keys/keys.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char	bytes[] = "\033[<0;40;19M\033[<32;41;19M"
		"\033[<0;41;19m\033[<64;5;6M\033[<65;5;6M\033[<2;1;1M"
		"\033[<2;1;1m\033[<35;9;9M";
	static const t_keys_kind	want[] = {KEYS_PRESS, KEYS_DRAG,
		KEYS_RELEASE, KEYS_WHEEL_UP, KEYS_WHEEL_DOWN, KEYS_RELEASE};
	t_keys				keys;
	t_keys_out			out;
	size_t				i;

	memset(&keys, 0, sizeof(keys));
	keys_parse(&keys, bytes, sizeof(bytes) - 1, &out);
	CHECK(out.count == sizeof(want) / sizeof(want[0]));
	for (i = 0; i < out.count; i++)
		CHECK(out.event[i].kind == want[i]);
	CHECK(out.event[0].x == 40 && out.event[0].y == 19);
	CHECK(out.event[1].x == 41 && out.event[1].y == 19);
	CHECK(out.event[3].x == 5 && out.event[3].y == 6);
	return (0);
}
