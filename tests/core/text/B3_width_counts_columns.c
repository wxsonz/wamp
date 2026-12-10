/* tests/core/text/B3: wide letters are 2 columns, marks are 0. */
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	CHECK(text_width("") == 0);
	CHECK(text_width("a") == 1);
	CHECK(text_width("日本") == 4);
	CHECK(text_width("ที่") == 1);
	CHECK(text_width("ไทย") == 3);
	CHECK(text_width("né") == 2);
	CHECK(text_width("e\xcc\x81") == 1);
	CHECK(text_width("한") == 2);
	CHECK(text_width("━●─▸") == 4);
	return (0);
}
