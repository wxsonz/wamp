/* tests/core/mpv/mpv_test.h: a t_mpv is too big for a test's stack, so
** the tests share this way of getting one. */
#ifndef MPV_TEST_H
# define MPV_TEST_H

# include <stdlib.h>
# include "core/mpv/mpv.h"
# include "tests/lib/wtest.h"

static inline t_mpv	*mpv_test_new(void)
{
	t_mpv	*mpv;

	mpv = malloc(sizeof(*mpv));
	if (mpv == NULL)
		exit(1);
	mpv_init(mpv);
	return (mpv);
}

#endif
