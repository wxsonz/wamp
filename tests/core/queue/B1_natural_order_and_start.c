/* tests/core/queue/B1: play order is natural, start is the chosen file. */
#include "core/queue/queue.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char *const	names[] = {
		"10 - ten.flac", "2 - two.FLAC", "b side.mp3", "A side.mp3",
		"02 - also two.ogg", "1 - one.opus",
	};
	static t_queue				queue;
	t_queue_in					in;

	in.names = names;
	in.count = 6;
	in.chosen = "10 - ten.flac";
	queue_build(&queue, &in);
	CHECK(queue.count == 6);
	CHECK_TEXT(queue.name[0], "1 - one.opus");
	CHECK_TEXT(queue.name[1], "02 - also two.ogg");
	CHECK_TEXT(queue.name[2], "2 - two.FLAC");
	CHECK_TEXT(queue.name[3], "10 - ten.flac");
	CHECK_TEXT(queue.name[4], "A side.mp3");
	CHECK_TEXT(queue.name[5], "b side.mp3");
	CHECK(queue.start == 3);
	CHECK(queue.dropped == 0);
	in.chosen = NULL;
	queue_build(&queue, &in);
	CHECK(queue.count == 6);
	CHECK(queue.start == 0);
	return (0);
}
