/* tests/core/json/B4: input that never closes ends at its NUL. */
#include "core/json/json.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char		out[16];
	double		number;
	const char	*item;
	int			count;

	CHECK(json_find("", "a") == NULL);
	CHECK(json_find("{", "a") == NULL);
	CHECK(json_find("{\"a", "a") == NULL);
	CHECK(json_find("{\"b\":[1,2,\"a\":3}", "a") == NULL);
	CHECK(json_find("{\"b\":\"never closes,\"a\":3}", "a") == NULL);
	CHECK(json_find("{\"a\"}", "a") == NULL);
	CHECK(json_get_text("\"cut \\", out, sizeof(out)));
	CHECK(json_get_text("\"cut \\u00", out, sizeof(out)));
	CHECK(!json_get_number("", &number));
	CHECK(!json_get_number("-", &number));
	count = 0;
	item = json_next("[1,[2,", NULL);
	while (item != NULL && count < 10)
	{
		count++;
		item = json_next("[1,[2,", item);
	}
	CHECK(count == 1);
	return (0);
}
