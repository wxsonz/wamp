/* tests/core/cover/B5: a big picture for tmux leaves in a few
** wrappers, not chafa's thousands, and none longer than tmux takes. */
#include <stdlib.h>
#include "core/cover/cover.h"
#include "core/text/text.h"
#include "tests/lib/wtest.h"

#define OPEN "\033Ptmux;"
#define CLOSE "\033\\"
#define SEAM CLOSE OPEN
#define HEAD OPEN "\033\033_Ga=T,U=1,q=2,f=32,s=40,v=40,c=4,r=2,i=17,m=1" \
	"\033\033\\" CLOSE
#define ROWS "\033[38;5;17m\xf4\x8e\xbb\xae\xcc\x85\xcc\x85\033[39m"
/* one of chafa's pieces: 4000 letters of picture in its own wrapper */
#define PIECE_DATA 4000
#define PIECES 300
/* tmux's input buffer: a wrapper longer than this is dropped */
#define TMUX_TAKES 1048576
#define DATA_CAP (PIECES * (PIECE_DATA + 64) + 1024)

static size_t	count(const char *text, const char *word);
static void		copy_without(char *out, const char *text, const char *word);

int	main(void)
{
	char		*data;
	char		*buf;
	char		*plain_in;
	char		*plain_out;
	t_text		made;
	t_text		out;
	t_cover_in	in;
	const char	*at;
	const char	*next;
	int32_t		i;

	data = malloc(DATA_CAP);
	buf = malloc(DATA_CAP);
	plain_in = malloc(DATA_CAP);
	plain_out = malloc(DATA_CAP);
	CHECK(data != NULL && buf != NULL && plain_in != NULL
		&& plain_out != NULL);
	/* 1. the picture as chafa cuts it: 301 wrappers, 1.2 MB */
	made = text_init(data, DATA_CAP);
	text_put(&made, HEAD);
	for (i = 0; i < PIECES; i++)
	{
		text_put(&made, OPEN "\033\033_Gm=1;");
		text_put_repeat(&made, "A", PIECE_DATA);
		text_put(&made, "\033\033\\" CLOSE);
	}
	text_put(&made, ROWS "\n");
	CHECK(count(data, OPEN) == PIECES + 1);
	in.kind = COVER_KITTY_TMUX;
	in.data = data;
	in.box = (t_box){3, 2, 10, 6};
	out = text_init(buf, DATA_CAP);
	cover_put(&out, &in);
	at = strstr(buf, "\033[4;6H");
	CHECK(at != NULL);
	at += 6;
	/* 2. few wrappers: 1.2 MB in pieces of the cap is three */
	CHECK(count(at, OPEN) == 3);
	CHECK(count(at, OPEN) == count(at, CLOSE OPEN) + 1);
	/* 3. none longer than tmux takes */
	next = strstr(at + 1, OPEN);
	while (next != NULL)
	{
		CHECK((size_t)(next - at) >= COVER_TMUX_WRAP_CAP);
		CHECK((size_t)(next - at) < TMUX_TAKES);
		at = next;
		next = strstr(at + 1, OPEN);
	}
	CHECK(strlen(at) < TMUX_TAKES);
	/* 4. the same commands in the same order, then the rows */
	data[strlen(data) - 1] = '\0';
	copy_without(plain_in, data, SEAM);
	copy_without(plain_out, strstr(buf, "\033[4;6H") + 6, SEAM);
	CHECK(strcmp(plain_in, plain_out) == 0);
	CHECK(strcmp(buf + strlen(buf) - strlen(CLOSE ROWS), CLOSE ROWS) == 0);
	/* 5. a kitty picture not for tmux is left as it is */
	in.kind = COVER_KITTY;
	in.data = "\033_Ga=T,c=4,r=2,m=1;AA" SEAM "AA\033\\";
	out = text_init(buf, DATA_CAP);
	cover_put(&out, &in);
	CHECK(strstr(buf, SEAM) != NULL);
	free(data);
	free(buf);
	free(plain_in);
	free(plain_out);
	return (0);
}

static size_t	count(const char *text, const char *word)
{
	size_t	found;

	found = 0;
	text = strstr(text, word);
	while (text != NULL)
	{
		found++;
		text = strstr(text + strlen(word), word);
	}
	return (found);
}

/* text with every word taken out */
static void	copy_without(char *out, const char *text, const char *word)
{
	const char	*hit;
	size_t		len;

	len = 0;
	hit = strstr(text, word);
	while (hit != NULL)
	{
		memcpy(out + len, text, (size_t)(hit - text));
		len += (size_t)(hit - text);
		text = hit + strlen(word);
		hit = strstr(text, word);
	}
	strcpy(out + len, text);
}
