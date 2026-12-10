/* tests/core/cover/B2: a picture made of letters, centred in its box. */
#include "core/cover/cover.h"
#include "core/text/text.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char		buf[1024];
	t_text		out;
	t_cover_in	in;

	/* 2 lines of 4 cells in a box of 8x4 at (3,2): one row down, two in */
	in.kind = COVER_SYMBOLS;
	in.data = "\033[0m\033[38;2;1;2;3m▄▄\033[48;2;9;9;9m▀▀\033[0m\n"
		"\033[31mab▀▀\033[0m\n";
	in.box = (t_box){3, 2, 8, 4};
	out = text_init(buf, sizeof(buf));
	cover_put(&out, &in);
	CHECK_TEXT(buf, "\033[2;3H        \033[3;3H        \033[4;3H        "
		"\033[5;3H        "
		"\033[3;5H\033[0m\033[38;2;1;2;3m▄▄\033[48;2;9;9;9m▀▀\033[0m\033[0m"
		"\033[4;5H\033[31mab▀▀\033[0m\033[0m");
	/* taller than its box: only the lines that fit */
	in.box = (t_box){1, 1, 4, 1};
	out = text_init(buf, sizeof(buf));
	cover_put(&out, &in);
	CHECK(strstr(buf, "ab") == NULL);
	CHECK(strstr(buf, "\033[1;1H\033[0m\033[38;2;1;2;3m▄▄") != NULL);
	return (0);
}
