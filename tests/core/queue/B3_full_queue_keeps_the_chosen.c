/* tests/core/queue/B3: a folder bigger than the queue is cut to one
** stretch that holds the chosen file, and the rest is counted. */
#include "core/queue/queue.h"
#include "tests/lib/wtest.h"

# define TOTAL 2500

int	main(void)
{
	static char			text[TOTAL][16];
	static const char	*names[TOTAL];
	static t_queue		queue;
	t_queue_in			in;
	uint32_t			i;

	for (i = 0; i < TOTAL; i++)
	{
		snprintf(text[i], sizeof(text[i]), "%u.mp3", i);
		names[i] = text[i];
	}
	in.names = names;
	in.count = TOTAL;
	in.chosen = "300.mp3";
	queue_build(&queue, &in);
	CHECK(queue.count == QUEUE_CAP);
	CHECK(queue.dropped == TOTAL - QUEUE_CAP);
	CHECK_TEXT(queue.name[queue.start], "300.mp3");
	CHECK(queue.start == 0);
	in.chosen = "2499.mp3";
	queue_build(&queue, &in);
	CHECK(queue.count == QUEUE_CAP);
	CHECK(queue.start == QUEUE_CAP - 1);
	CHECK_TEXT(queue.name[queue.start], "2499.mp3");
	CHECK_TEXT(queue.name[0], "500.mp3");
	return (0);
}
