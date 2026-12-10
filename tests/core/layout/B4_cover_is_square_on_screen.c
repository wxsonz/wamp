/* tests/core/layout/B4: the cover's size follows the cell's shape and
** stays under 45 % of the window. */
#include "tests/core/layout/layout_test.h"

int	main(void)
{
	t_layout	l;
	t_layout_in	in;

	memset(&in, 0, sizeof(in));
	in.cols = 92;
	in.rows = 22;
	in.has_cover = true;
	layout_place(&l, &in);
	CHECK(l.cell_ratio_pct == 50);
	CHECK(l.cover.h == l.body.h && l.cover.w == 2 * l.cover.h);
	in.cell_w_px = 10;
	in.cell_h_px = 25;
	layout_place(&l, &in);
	CHECK(l.cell_ratio_pct == 40);
	CHECK(l.cover.w * 40 / 100 == l.cover.h);
	in.cell_w_px = 100;
	in.cell_h_px = 10;
	layout_place(&l, &in);
	CHECK(l.cell_ratio_pct == 80);
	/* a tall narrow window: the width limit wins, the height follows */
	in.cell_w_px = 0;
	in.cols = 50;
	in.rows = 40;
	layout_place(&l, &in);
	CHECK(l.cover.w == 22 && l.cover.h == 11);
	in.shows_help = true;
	layout_place(&l, &in);
	CHECK(l.cover.w == 0 && l.info.w == 0 && l.part[LAYOUT_LIST].w == 0);
	CHECK(l.help.w > 0 && l.help.h == l.body.h);
	in.shows_help = false;
	in.has_cover = false;
	layout_place(&l, &in);
	CHECK(l.cover.w == 0 && l.info.x == l.body.x);
	return (0);
}
