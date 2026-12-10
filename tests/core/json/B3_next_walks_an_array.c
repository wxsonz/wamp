/* tests/core/json/B3: every item of an array, once. */
#include "core/json/json.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	const char	*array;
	const char	*item;
	int			count;
	char		text[8];

	array = "[1,\"a,b\",{\"k\":[2]} , true]";
	count = 0;
	item = json_next(array, NULL);
	while (item != NULL)
	{
		count++;
		if (count == 2)
		{
			CHECK(json_get_text(item, text, sizeof(text)));
			CHECK_TEXT(text, "a,b");
		}
		if (count == 4)
			CHECK(json_is_true(item));
		item = json_next(array, item);
	}
	CHECK(count == 4);
	CHECK(json_next("[]", NULL) == NULL);
	CHECK(json_next(" [ ] ", NULL) == NULL);
	CHECK(json_next("{}", NULL) == NULL);
	CHECK(json_next(NULL, NULL) == NULL);
	return (0);
}
