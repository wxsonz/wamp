/* core/text/text.c: text built into a caller's fixed buffer, measured in
** terminal columns. core/text/CONTRACT.md */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "core/text/text.h"

typedef struct s_span
{
	uint32_t	first;
	uint32_t	last;
	int32_t		cols;
}	t_span;

/* the code points that don't take one column: marks that sit on the
** letter before them (0) and East Asian wide letters (2). Rows are in
** code point order. Not all of Unicode: see the contract */
static const t_span	SPANS[] = {
	{0x0300, 0x036f, 0},
	{0x0483, 0x0489, 0},
	{0x0591, 0x05bd, 0},
	{0x0610, 0x061a, 0},
	{0x064b, 0x065f, 0},
	{0x0e31, 0x0e31, 0},
	{0x0e34, 0x0e3a, 0},
	{0x0e47, 0x0e4e, 0},
	{0x0eb1, 0x0eb1, 0},
	{0x0eb4, 0x0ebc, 0},
	{0x0ec8, 0x0ece, 0},
	{0x1100, 0x115f, 2},
	{0x1ab0, 0x1aff, 0},
	{0x1dc0, 0x1dff, 0},
	{0x200b, 0x200f, 0},
	{0x2028, 0x202e, 0},
	{0x2060, 0x2064, 0},
	{0x20d0, 0x20f0, 0},
	{0x2e80, 0x303e, 2},
	{0x3041, 0x3098, 2},
	{0x3099, 0x309a, 0},
	{0x309b, 0x33ff, 2},
	{0x3400, 0x4dbf, 2},
	{0x4e00, 0x9fff, 2},
	{0xa000, 0xa4cf, 2},
	{0xa960, 0xa97f, 2},
	{0xac00, 0xd7a3, 2},
	{0xf900, 0xfaff, 2},
	{0xfe00, 0xfe0f, 0},
	{0xfe20, 0xfe2f, 0},
	{0xfe30, 0xfe4f, 2},
	{0xfeff, 0xfeff, 0},
	{0xff00, 0xff60, 2},
	{0xffe0, 0xffe6, 2},
	{0x1f300, 0x1f64f, 2},
	{0x1f680, 0x1f6ff, 2},
	{0x1f900, 0x1f9ff, 2},
	{0x20000, 0x3fffd, 2},
	{0xe0100, 0xe01ef, 0},
};

static size_t	utf8_next(const unsigned char *s, uint32_t *cp);
static int32_t	cp_cols(uint32_t cp);

t_text	text_init(char *buf, size_t cap)
{
	t_text	t;

	assert(cap >= 1 && "a text needs room for its NUL");
	t.data = buf;
	t.cap = cap;
	t.len = 0;
	t.full = false;
	buf[0] = '\0';
	return (t);
}

void	text_putn(t_text *t, const char *s, size_t n)
{
	size_t	room;

	if (t->full)
		return ;
	room = t->cap - 1 - t->len;
	if (n > room)
	{
		n = room;
		t->full = true;
	}
	memcpy(t->data + t->len, s, n);
	t->len += n;
	t->data[t->len] = '\0';
}

void	text_put(t_text *t, const char *s)
{
	text_putn(t, s, strlen(s));
}

void	text_putf(t_text *t, const char *fmt, ...)
{
	va_list	args;
	int		wrote;
	size_t	room;

	if (t->full)
		return ;
	room = t->cap - t->len;
	va_start(args, fmt);
	wrote = vsnprintf(t->data + t->len, room, fmt, args);
	va_end(args);
	assert(wrote >= 0 && "a format vsnprintf refuses");
	if ((size_t)wrote >= room)
	{
		t->len = t->cap - 1;
		t->full = true;
	}
	else
		t->len += (size_t)wrote;
}

void	text_put_cp(t_text *t, uint32_t cp)
{
	char	bytes[4];
	size_t	n;

	assert(cp <= 0x10ffff && "past Unicode's last code point");
	if (cp < 0x80)
	{
		bytes[0] = (char)cp;
		n = 1;
	}
	else if (cp < 0x800)
	{
		bytes[0] = (char)(0xc0 | (cp >> 6));
		bytes[1] = (char)(0x80 | (cp & 0x3f));
		n = 2;
	}
	else if (cp < 0x10000)
	{
		bytes[0] = (char)(0xe0 | (cp >> 12));
		bytes[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
		bytes[2] = (char)(0x80 | (cp & 0x3f));
		n = 3;
	}
	else
	{
		bytes[0] = (char)(0xf0 | (cp >> 18));
		bytes[1] = (char)(0x80 | ((cp >> 12) & 0x3f));
		bytes[2] = (char)(0x80 | ((cp >> 6) & 0x3f));
		bytes[3] = (char)(0x80 | (cp & 0x3f));
		n = 4;
	}
	text_putn(t, bytes, n);
}

void	text_put_repeat(t_text *t, const char *unit, int32_t count)
{
	int32_t	i;

	for (i = 0; i < count; i++)
		text_put(t, unit);
}

void	text_put_json(t_text *t, const char *s)
{
	size_t	i;

	text_put(t, "\"");
	for (i = 0; s[i] != '\0'; i++)
	{
		if (s[i] == '"' || s[i] == '\\')
		{
			text_putn(t, "\\", 1);
			text_putn(t, s + i, 1);
		}
		else if ((unsigned char)s[i] < 0x20)
			text_putf(t, "\\u%04x", (unsigned int)(unsigned char)s[i]);
		else
			text_putn(t, s + i, 1);
	}
	text_put(t, "\"");
}

int32_t	text_width(const char *s)
{
	const unsigned char	*at;
	int32_t				cols;
	uint32_t			cp;

	at = (const unsigned char *)s;
	cols = 0;
	while (*at != '\0')
	{
		at += utf8_next(at, &cp);
		cols += cp_cols(cp);
	}
	return (cols);
}

int32_t	text_put_clip(t_text *t, const char *s, int32_t cols)
{
	const unsigned char	*at;
	int32_t				used;
	int32_t				budget;

	if (cols <= 0)
		return (0);
	at = (const unsigned char *)s;
	used = 0;
	/* 1. all of it when it fits; else keep one column for the mark */
	budget = cols;
	if (text_width(s) > cols)
		budget = cols - 1;
	/* 2. copy letters while they fit; a control byte shows as a space */
	uint32_t	cp;
	size_t		took;

	while (*at != '\0')
	{
		took = utf8_next(at, &cp);
		if (used + cp_cols(cp) > budget)
			break ;
		if (cp < 0x20 || cp == 0x7f)
			cp = ' ';
		text_put_cp(t, cp);
		used += cp_cols(cp);
		at += took;
	}
	/* 3. mark the cut */
	if (*at != '\0')
	{
		text_put(t, "…");
		used++;
	}
	return (used);
}

/* decode the unit at s (never empty) into *cp and return its bytes: one
** ASCII byte, a whole sequence, or the start of a broken one, which
** becomes U+FFFD. The NUL at the end stops a sequence cut short */
static size_t	utf8_next(const unsigned char *s, uint32_t *cp)
{
	size_t		need;
	size_t		k;
	uint32_t	value;

	if (s[0] < 0x80)
	{
		*cp = s[0];
		return (1);
	}
	need = 0;
	if (s[0] >= 0xc2 && s[0] <= 0xdf)
		need = 2;
	else if (s[0] >= 0xe0 && s[0] <= 0xef)
		need = 3;
	else if (s[0] >= 0xf0 && s[0] <= 0xf4)
		need = 4;
	/* the lead byte keeps the bits below its length marker */
	value = s[0] & (0xffu >> (need + 1));
	k = 1;
	while (k < need && (s[k] & 0xc0) == 0x80)
	{
		value = (value << 6) | (s[k] & 0x3f);
		k++;
	}
	if (need == 0 || k != need || value > 0x10ffff)
	{
		*cp = 0xfffd;
		return (k);
	}
	*cp = value;
	return (need);
}

static int32_t	cp_cols(uint32_t cp)
{
	size_t	i;

	for (i = 0; i < sizeof(SPANS) / sizeof(SPANS[0]); i++)
	{
		if (cp < SPANS[i].first)
			return (1);
		if (cp <= SPANS[i].last)
			return (SPANS[i].cols);
	}
	return (1);
}
