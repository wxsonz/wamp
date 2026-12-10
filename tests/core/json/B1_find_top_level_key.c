/* tests/core/json/B1: a key is found past nested values. */
#include "core/json/json.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	const char	*line;
	double		number;

	line = " {\"a\":{\"id\":1,\"x\":[1,{\"id\":2}]},\"s\":\"{,\\\"id\\\":9\","
		" \"id\" : 7 ,\"t\":true}";
	CHECK(json_get_number(json_find(line, "id"), &number));
	CHECK(number == 7);
	CHECK(json_is_true(json_find(line, "t")));
	CHECK(!json_is_true(json_find(line, "id")));
	CHECK(json_find(line, "i") == NULL);
	CHECK(json_find(line, "nope") == NULL);
	CHECK(json_find("[1,2]", "id") == NULL);
	CHECK(json_find(NULL, "id") == NULL);
	CHECK(!json_get_number(json_find(line, "s"), &number));
	return (0);
}
