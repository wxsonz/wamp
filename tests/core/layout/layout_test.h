/* tests/core/layout/layout_test.h: every placed box of a layout, to
** check them against the window and against each other. */
#ifndef LAYOUT_TEST_H
# define LAYOUT_TEST_H

# include "core/layout/layout.h"
# include "tests/lib/wtest.h"

# define LAYOUT_TEST_BOXES (LAYOUT_PART_COUNT + 6)

static inline size_t	layout_test_boxes(const t_layout *l, t_box *out)
{
	size_t	n;
	size_t	part;

	n = 0;
	out[n++] = l->cover;
	out[n++] = l->info;
	out[n++] = l->head;
	out[n++] = l->help;
	out[n++] = l->time_left;
	out[n++] = l->time_right;
	for (part = LAYOUT_NONE + 1; part < LAYOUT_PART_COUNT; part++)
		out[n++] = l->part[part];
	return (n);
}

/* 0 when every placed box is inside the window and none overlap */
static inline int	layout_test_is_sound(const t_layout *l)
{
	t_box	b[LAYOUT_TEST_BOXES];
	size_t	n;
	size_t	i;
	size_t	j;

	n = layout_test_boxes(l, b);
	for (i = 0; i < n; i++)
	{
		if (b[i].w == 0)
			continue ;
		CHECK(b[i].w > 0 && b[i].h > 0);
		CHECK(b[i].x >= 1 && b[i].y >= 1);
		CHECK(b[i].x + b[i].w - 1 <= l->cols);
		CHECK(b[i].y + b[i].h - 1 <= l->rows);
		for (j = i + 1; j < n; j++)
		{
			if (b[j].w == 0)
				continue ;
			CHECK(b[i].x + b[i].w <= b[j].x || b[j].x + b[j].w <= b[i].x
				|| b[i].y + b[i].h <= b[j].y || b[j].y + b[j].h <= b[i].y);
		}
	}
	return (0);
}

#endif
