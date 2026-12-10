/* tests/core/json/B2: strings come out as UTF-8, cut between letters. */
#include "core/json/json.h"
#include "tests/lib/wtest.h"

int	main(void)
{
	char	out[32];
	char	small[8];

	CHECK(json_get_text("\"a\\\"b\\\\c\\/d\\n\\t\"", out, sizeof(out)));
	CHECK_TEXT(out, "a\"b\\c/d\n\t");
	CHECK(json_get_text("\"\\u0e17 \\ud83c\\udfb5 \\u00e9 日\"", out,
			sizeof(out)));
	CHECK_TEXT(out, "ท 🎵 é 日");
	/* 8 bytes: two 3-byte letters and the NUL; a third would be split */
	CHECK(json_get_text("\"日本語のタイトル\"", small, sizeof(small)));
	CHECK_TEXT(small, "日本");
	CHECK(!json_get_text("12", out, sizeof(out)));
	CHECK_TEXT(out, "");
	CHECK(!json_get_text(NULL, out, sizeof(out)));
	CHECK(json_get_text("\"lone \\ud83c x\"", out, sizeof(out)));
	CHECK_TEXT(out, "lone \xef\xbf\xbd x");
	return (0);
}
