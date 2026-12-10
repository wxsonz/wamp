/* tests/lib/wtest.h: what a C test needs: a check that names its line.
** tests/lib/CONTRACT.md */
#ifndef WTEST_H
# define WTEST_H

# include <stdio.h>
# include <string.h>

# define CHECK(cond) \
	do \
	{ \
		if (!(cond)) \
		{ \
			fprintf(stderr, "%s:%d: not true: %s\n", __FILE__, __LINE__, \
				#cond); \
			return (1); \
		} \
	} while (0)

# define CHECK_TEXT(got, want) \
	do \
	{ \
		if (strcmp((got), (want)) != 0) \
		{ \
			fprintf(stderr, "%s:%d: got \"%s\", want \"%s\"\n", __FILE__, \
				__LINE__, (got), (want)); \
			return (1); \
		} \
	} while (0)

#endif
