/* tests/core/cover/B1: the track's own picture, else the folder's. */
#include "core/cover/cover.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	static const char *const	names[] = {
		"01 - Song.flac", "notes.txt", "my-artwork-big.png", "Folder.JPG",
		"01 - song.PNG", "back.jpg", "cover.txt", "zz front.jpeg",
		"a front.webp", "art",
	};
	static const char *const	plain[] = {"a.flac", "b.jpg", "c.mp3"};

	CHECK(cover_pick(names, 10, "01 - Song.flac", COVER_PASS_OWN) == 4);
	CHECK(cover_pick(names, 10, "02 - Other.flac", COVER_PASS_OWN) == -1);
	/* "folder" exactly beats every name that only contains a word */
	CHECK(cover_pick(names, 10, "01 - Song.flac", COVER_PASS_FOLDER) == 3);
	/* without it: "front" inside two names, the one that sorts first */
	CHECK(cover_pick(names + 4, 6, "x.flac", COVER_PASS_FOLDER) == 4);
	CHECK(cover_pick(names, 3, "x.flac", COVER_PASS_FOLDER) == 2);
	CHECK(cover_pick(plain, 3, "a.flac", COVER_PASS_FOLDER) == -1);
	CHECK(cover_pick(plain, 3, "b.flac", COVER_PASS_OWN) == 1);
	CHECK(cover_pick(plain, 0, "b.flac", COVER_PASS_OWN) == -1);
	return (0);
}
