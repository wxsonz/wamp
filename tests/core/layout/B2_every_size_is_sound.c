/* tests/core/layout/B2: no size makes parts overlap or leave the
** window. */
#include "tests/core/layout/layout_test.h"

int	main(void)
{
	t_layout	l;
	t_layout_in	in;
	int			flags;

	memset(&in, 0, sizeof(in));
	for (in.cols = 1; in.cols <= 120; in.cols++)
	{
		for (in.rows = 1; in.rows <= 40; in.rows++)
		{
			for (flags = 0; flags < 16; flags++)
			{
				in.has_cover = (flags & 1) != 0;
				in.has_queue = (flags & 2) != 0;
				in.shows_help = (flags & 4) != 0;
				in.duration_s = 40;
				if ((flags & 8) != 0)
					in.duration_s = 40000;
				layout_place(&l, &in);
				CHECK(l.is_too_small == (in.cols < 16 || in.rows < 3));
				if (layout_test_is_sound(&l) != 0)
				{
					fprintf(stderr, "at %dx%d flags %d\n", in.cols,
						in.rows, flags);
					return (1);
				}
				if (l.is_too_small)
					CHECK(l.part[LAYOUT_TOGGLE].w == 0 && l.info.w == 0);
				else
					CHECK(l.part[LAYOUT_TOGGLE].w > 0 && l.time_left.w > 0);
			}
		}
	}
	return (0);
}
