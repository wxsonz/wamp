/* tests/core/draw/B3: a frame clears what an older one left, except
** the cells of a picture that is on screen. */
#include "tests/core/draw/draw_test.h"

/* how many cells still show the fill, inside and outside the cover */
static void	count_fill(const t_draw_test *t, int32_t *inside,
				int32_t *outside)
{
	t_box	c;
	int32_t	x;
	int32_t	y;

	c = t->layout.cover;
	*inside = 0;
	*outside = 0;
	for (y = 1; y <= t->screen.rows; y++)
	{
		for (x = 1; x <= t->screen.cols; x++)
		{
			if (t->screen.cell[y][x] != '#')
				continue ;
			if (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h)
				(*inside)++;
			else
				(*outside)++;
		}
	}
}

int	main(void)
{
	static t_draw_test	t;
	int32_t				inside;
	int32_t				outside;
	t_box				c;

	draw_test_init(&t, 92, 22);
	/* no picture: every cell is redrawn, the cover box holds a frame */
	CHECK(draw_test_render(&t, '#') == 0);
	count_fill(&t, &inside, &outside);
	CHECK(inside == 0 && outside == 0);
	c = t.layout.cover;
	CHECK(t.screen.cell[c.y][c.x] == 0x256d);
	CHECK(t.screen.cell[c.y + c.h - 1][c.x + c.w - 1] == 0x256f);
	CHECK(t.screen.cell[c.y + c.h / 2][c.x + 1 + (c.w - 2) / 2] == 0x266a);
	/* a picture is up: its cells keep what they had */
	t.in.has_art = true;
	CHECK(draw_test_render(&t, '#') == 0);
	count_fill(&t, &inside, &outside);
	CHECK(inside == c.w * c.h && outside == 0);
	/* help, a small window, no cover: nothing of the old frame stays */
	t.in.has_art = false;
	t.ui.shows_help = true;
	CHECK(draw_test_render(&t, '#') == 0);
	count_fill(&t, &inside, &outside);
	CHECK(inside == 0 && outside == 0);
	t.ui.shows_help = false;
	t.place.cols = 30;
	t.place.rows = 8;
	CHECK(draw_test_render(&t, '#') == 0);
	count_fill(&t, &inside, &outside);
	CHECK(inside == 0 && outside == 0);
	free(t.mpv);
	return (0);
}
