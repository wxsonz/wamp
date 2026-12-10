/* tests/core/layout/B1: at 92x22 everything is on screen. */
#include "tests/core/layout/layout_test.h"

int	main(void)
{
	t_layout	l;
	t_layout_in	in;
	size_t		part;

	memset(&in, 0, sizeof(in));
	in.cols = 92;
	in.rows = 22;
	in.has_cover = true;
	in.has_queue = true;
	in.duration_s = 40;
	layout_place(&l, &in);
	CHECK(!l.is_too_small && !l.has_short_labels);
	CHECK(l.cover.w > 0 && l.info.w > 0 && l.head.w > 0 && l.help.w == 0);
	CHECK(l.time_left.w == 4 && l.time_right.w == 4);
	for (part = LAYOUT_NONE + 1; part < LAYOUT_PART_COUNT; part++)
		CHECK(l.part[part].w > 0);
	CHECK(layout_test_is_sound(&l) == 0);
	CHECK(l.part[LAYOUT_HINT].y == 21);
	CHECK(l.part[LAYOUT_TOGGLE].y == 20 && l.part[LAYOUT_VOLBAR].y == 20);
	CHECK(l.part[LAYOUT_BAR].y == 19);
	CHECK(l.part[LAYOUT_BAR].x == 9 && l.part[LAYOUT_BAR].w == 76);
	CHECK(l.info.x == l.cover.x + l.cover.w + 3);
	CHECK(l.part[LAYOUT_LIST].y + l.part[LAYOUT_LIST].h == 18);
	return (0);
}
