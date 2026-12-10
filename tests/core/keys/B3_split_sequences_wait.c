/* tests/core/keys/B3: the same bytes give the same events however the
** reads split them. */
#include "core/keys/keys.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char	bytes[] = "a\033[<0;40;19Mท\033[1;2C\033OAz";
	t_keys				keys;
	t_keys_out			whole;
	t_keys_out			part;
	t_keys_event		got[16];
	size_t				count;
	size_t				cut;
	size_t				i;

	memset(&keys, 0, sizeof(keys));
	keys_parse(&keys, bytes, sizeof(bytes) - 1, &whole);
	CHECK(whole.count == 6);
	/* every split point except right after an ESC (the B3 exception) */
	for (cut = 1; cut < sizeof(bytes) - 1; cut++)
	{
		if (bytes[cut - 1] == '\033')
			continue ;
		memset(&keys, 0, sizeof(keys));
		count = 0;
		keys_parse(&keys, bytes, cut, &part);
		for (i = 0; i < part.count; i++)
			got[count++] = part.event[i];
		keys_parse(&keys, bytes + cut, sizeof(bytes) - 1 - cut, &part);
		for (i = 0; i < part.count; i++)
			got[count++] = part.event[i];
		CHECK(count == whole.count);
		for (i = 0; i < count; i++)
		{
			CHECK(got[i].kind == whole.event[i].kind);
			CHECK(got[i].code == whole.event[i].code);
			CHECK(got[i].x == whole.event[i].x);
		}
		CHECK(keys.pending_len == 0);
	}
	return (0);
}
