/* tests/core/cover/B3: kitty and sixel pictures, and taking one away. */
#include "core/cover/cover.h"
#include "core/text/text.h"
#include "tests/lib/wtest.h"

#define KITTY_DATA "\033_Ga=T,f=32,s=200,v=100,c=20,r=5,m=1,q=2\033\\" \
	"\033_Gm=0;AAAA\033\\"

int	main(void)
{
	char		buf[1024];
	t_text		out;
	t_cover_in	in;

	/* 20x5 cells in a 30x9 box at (3,2): 5 in, 2 down */
	in.kind = COVER_KITTY;
	in.data = KITTY_DATA;
	in.box = (t_box){3, 2, 30, 9};
	out = text_init(buf, sizeof(buf));
	cover_put(&out, &in);
	CHECK(strncmp(buf, "\033_Ga=d,d=A\033\\\033[2;3H", 17) == 0);
	CHECK(strstr(buf, "\033[4;8H" KITTY_DATA) != NULL);
	CHECK(strlen(strstr(buf, "\033[4;8H")) == 6 + strlen(KITTY_DATA));
	in.kind = COVER_SIXEL;
	in.data = "\033P0;1;0q\"1;1;8;8#0~~\033\\";
	out = text_init(buf, sizeof(buf));
	cover_put(&out, &in);
	CHECK(strncmp(buf, "\033[2;3H ", 7) == 0);
	CHECK(strstr(buf, "\033[2;3H\033P0;1;0q") != NULL);
	in.kind = COVER_KITTY;
	out = text_init(buf, sizeof(buf));
	cover_put_clear(&out, &in);
	CHECK_TEXT(buf, "\033_Ga=d,d=A\033\\");
	out = text_init(buf, sizeof(buf));
	in.kind = COVER_SIXEL;
	cover_put_clear(&out, &in);
	in.kind = COVER_SYMBOLS;
	cover_put_clear(&out, &in);
	in.kind = COVER_OFF;
	cover_put_clear(&out, &in);
	CHECK_TEXT(buf, "");
	return (0);
}
