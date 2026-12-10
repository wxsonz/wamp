/* tests/core/layout/B3: a cell belongs to the part whose box holds it. */
#include "tests/core/layout/layout_test.h"

int	main(void)
{
	t_layout	l;
	t_layout_in	in;
	t_box		b;
	size_t		part;

	memset(&in, 0, sizeof(in));
	in.cols = 92;
	in.rows = 22;
	in.has_cover = true;
	in.has_queue = true;
	layout_place(&l, &in);
	for (part = LAYOUT_NONE + 1; part < LAYOUT_PART_COUNT; part++)
	{
		b = l.part[part];
		CHECK(layout_hit(&l, b.x, b.y) == (t_layout_part)part);
		CHECK(layout_hit(&l, b.x + b.w - 1, b.y + b.h - 1)
			== (t_layout_part)part);
		CHECK(layout_hit(&l, b.x + b.w, b.y) != (t_layout_part)part);
	}
	CHECK(layout_hit(&l, l.cover.x + 1, l.cover.y + 1) == LAYOUT_NONE);
	CHECK(layout_hit(&l, l.info.x, l.info.y) == LAYOUT_NONE);
	CHECK(layout_hit(&l, 1, 1) == LAYOUT_NONE);
	CHECK(layout_hit(&l, 0, 0) == LAYOUT_NONE);
	CHECK(layout_hit(&l, 500, 500) == LAYOUT_NONE);
	return (0);
}
