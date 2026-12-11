/* tests/core/cover/B4: a kitty picture wrapped for tmux: put whole,
** and taken away by its own id only. */
#include "core/cover/cover.h"
#include "core/text/text.h"
#include "tests/lib/wtest.h"

/* what chafa --format kitty --passthrough tmux writes, cut short: the
** picture's data in tmux's wrapping, then two rows of placeholders */
#define SEND "\033Ptmux;\033\033_Ga=T,U=1,q=2,f=32,s=40,v=40,c=4,r=2," \
	"i=17,m=1\033\033\\\033\\\033Ptmux;\033\033_Gm=0;AAAA\033\033\\\033\\"
/* the same two commands in one wrapper: the seam left out (B5) */
#define SENT "\033Ptmux;\033\033_Ga=T,U=1,q=2,f=32,s=40,v=40,c=4,r=2," \
	"i=17,m=1\033\033\\\033\033_Gm=0;AAAA\033\033\\\033\\"
#define ROWS "\033[38;5;17m\xf4\x8e\xbb\xae\xcc\x85\xcc\x85\033[4D\033D" \
	"\033[38;5;17m\xf4\x8e\xbb\xae\xcc\x8d\xcc\x85\033[39m"
#define GONE "\033Ptmux;\033\033_Ga=d,d=I,i=17,q=2\033\033\\\033\\"

int	main(void)
{
	char		buf[2048];
	t_text		out;
	t_cover_in	in;
	const char	*at;

	/* 4x2 cells in a 10x6 box at (3,2): 3 in, 2 down */
	in.kind = COVER_KITTY_TMUX;
	in.data = SEND ROWS "\n";
	in.box = (t_box){3, 2, 10, 6};
	out = text_init(buf, sizeof(buf));
	cover_put(&out, &in);
	/* never the delete-everything of a terminal that is all ours */
	CHECK(strstr(buf, "d=A") == NULL);
	at = strstr(buf, "\033[4;6H");
	CHECK(at != NULL);
	/* whole, and nothing after it: no newline */
	CHECK_TEXT(at + 6, SENT ROWS);
	/* taking it away: this picture, by its id */
	out = text_init(buf, sizeof(buf));
	cover_put_clear(&out, &in);
	CHECK_TEXT(buf, GONE);
	/* no id to go by, or no picture: nothing */
	out = text_init(buf, sizeof(buf));
	in.data = "\033Ptmux;\033\033_Ga=T,U=1,c=4,r=2,m=1\033\033\\\033\\";
	cover_put_clear(&out, &in);
	in.data = NULL;
	cover_put_clear(&out, &in);
	CHECK_TEXT(buf, "");
	return (0);
}
