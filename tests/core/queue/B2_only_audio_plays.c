/* tests/core/queue/B2: other files are left out; a chosen one that
** isn't audio plays alone. */
#include "core/queue/queue.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char *const	names[] = {
		"cover.jpg", "a.flac", "notes.txt", "clip.mkv", ".hidden.mp3x",
		"noext", "b.Mp3", "flac",
	};
	static t_queue				queue;
	t_queue_in					in;

	CHECK(queue_is_audio("a.OPUS"));
	CHECK(!queue_is_audio("a.flacx"));
	CHECK(!queue_is_audio("a.fla"));
	CHECK(!queue_is_audio(".flac"));
	in.names = names;
	in.count = 8;
	in.chosen = "b.Mp3";
	queue_build(&queue, &in);
	CHECK(queue.count == 2);
	CHECK_TEXT(queue.name[0], "a.flac");
	CHECK(queue.start == 1);
	in.chosen = "clip.mkv";
	queue_build(&queue, &in);
	CHECK(queue.count == 1);
	CHECK_TEXT(queue.name[0], "clip.mkv");
	CHECK(queue.start == 0);
	in.count = 1;
	in.chosen = NULL;
	queue_build(&queue, &in);
	CHECK(queue.count == 0);
	return (0);
}
