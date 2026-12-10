/* tests/core/keys/B4: too many events, or a sequence that never ends,
** is dropped and counted. */
#include "core/keys/keys.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static char	bytes[KEYS_INPUT_CAP];
	t_keys		keys;
	t_keys_out	out;

	memset(&keys, 0, sizeof(keys));
	memset(bytes, 'j', sizeof(bytes));
	keys_parse(&keys, bytes, sizeof(bytes), &out);
	CHECK(out.count == KEYS_EVENT_CAP);
	CHECK(keys.dropped == KEYS_INPUT_CAP - KEYS_EVENT_CAP);
	memset(&keys, 0, sizeof(keys));
	memset(bytes, '1', sizeof(bytes));
	bytes[0] = '\033';
	bytes[1] = '[';
	keys_parse(&keys, bytes, 100, &out);
	CHECK(out.count == 0);
	CHECK(keys.dropped == 1);
	CHECK(keys.pending_len == 0);
	keys_parse(&keys, "x", 1, &out);
	CHECK(out.count == 1 && out.event[0].code == 'x');
	return (0);
}
