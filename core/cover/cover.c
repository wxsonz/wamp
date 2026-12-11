/* core/cover/cover.c: which picture is a track's cover, and where a
** rendered one goes on screen. core/cover/CONTRACT.md */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core/cover/cover.h"
#include "core/text/text.h"

/* kitty: delete every picture on screen and free its data */
#define KITTY_DELETE "\033_Ga=d,d=A\033\\"
/* the same for one picture by its id, in tmux's wrapping (every ESC
** doubled, inside ESC P tmux; ... ESC \); q=2: no answer wanted */
#define TMUX_DELETE "\033Ptmux;\033\033_Ga=d,d=I,i=%d,q=2\033\033\\\033\\"
/* where one of chafa's tmux wrappers ends and the next starts */
#define TMUX_SEAM "\033\\\033Ptmux;"
/* how far into chafa's kitty output its header can reach */
#define KITTY_HEAD_CAP 128
#define STEM_CAP 256

static const char *const	IMAGE_EXTS[] = {
	"jpg", "jpeg", "png", "webp", "bmp", "gif",
};

/* the names people give a folder's cover, likeliest first */
static const char *const	COVER_WORDS[] = {
	"cover", "folder", "front", "albumart", "album", "art", "artwork",
	"thumb",
};

static void		put_joined(t_text *out, const char *data, size_t len);
static bool		copy_stem(char *out, const char *name, bool must_be_image);
static void		measure(const t_cover_in *in, int32_t *cols, int32_t *rows);
static int32_t	header_number(const char *head, const char *key);

int32_t	cover_pick(const char *const *names, uint32_t count,
			const char *track, t_cover_pass pass)
{
	char		want[STEM_CAP];
	char		stem[STEM_CAP];
	int32_t		best;
	size_t		best_rank;
	size_t		rank;
	size_t		word;
	size_t		words;
	uint32_t	i;

	words = sizeof(COVER_WORDS) / sizeof(COVER_WORDS[0]);
	best = -1;
	best_rank = 2 * words;
	copy_stem(want, track, false);
	for (i = 0; i < count; i++)
	{
		if (!copy_stem(stem, names[i], true))
			continue ;
		/* 1. rank this picture: an exact word beats a word inside a
		**    longer name; among each, the word's place in the table */
		rank = 2 * words;
		if (pass == COVER_PASS_OWN && strcmp(stem, want) == 0)
			rank = 0;
		for (word = 0; pass == COVER_PASS_FOLDER && word < words; word++)
		{
			if (strcmp(stem, COVER_WORDS[word]) == 0 && word < rank)
				rank = word;
			else if (strstr(stem, COVER_WORDS[word]) != NULL
				&& words + word < rank)
				rank = words + word;
		}
		/* 2. keep the best; equal rank: the name that sorts first */
		if (rank < best_rank || (rank == best_rank && rank < 2 * words
				&& strcmp(names[i], names[best]) < 0))
		{
			best = (int32_t)i;
			best_rank = rank;
		}
	}
	return (best);
}

void	cover_put(t_text *out, const t_cover_in *in)
{
	t_box		box;
	int32_t		cols;
	int32_t		rows;
	int32_t		row;
	const char	*line;
	size_t		len;

	box = in->box;
	/* 1. take the old picture away and blank the box */
	cover_put_clear(out, in);
	for (row = 0; row < box.h; row++)
	{
		text_putf(out, "\033[%d;%dH", box.y + row, box.x);
		text_put_repeat(out, " ", box.w);
	}
	/* 2. centre the picture by the size it says it has */
	measure(in, &cols, &rows);
	box.x += (box.w - cols) / 2;
	box.y += (box.h - rows) / 2;
	/* 3. pixels are one blob at the corner (without the newline chafa
	**    ends it with); symbols go line by line */
	if (in->kind != COVER_SYMBOLS)
	{
		len = strlen(in->data);
		while (len > 0 && in->data[len - 1] == '\n')
			len--;
		text_putf(out, "\033[%d;%dH", box.y, box.x);
		if (in->kind == COVER_KITTY_TMUX)
			put_joined(out, in->data, len);
		else
			text_putn(out, in->data, len);
		return ;
	}
	line = in->data;
	for (row = 0; row < rows; row++)
	{
		len = strcspn(line, "\n");
		text_putf(out, "\033[%d;%dH", box.y + row, box.x);
		text_putn(out, line, len);
		text_put(out, "\033[0m");
		line += len;
		if (*line == '\n')
			line++;
	}
}

void	cover_put_clear(t_text *out, const t_cover_in *in)
{
	char	head[KITTY_HEAD_CAP];
	int32_t	id;

	if (in->kind == COVER_KITTY)
		text_put(out, KITTY_DELETE);
	if (in->kind != COVER_KITTY_TMUX || in->data == NULL)
		return ;
	/* through tmux the terminal is shared with other panes: only our
	** picture goes */
	snprintf(head, sizeof(head), "%s", in->data);
	id = header_number(head, "i=");
	if (id > 0)
		text_putf(out, TMUX_DELETE, id);
}

/* chafa's picture for tmux with its wrappers joined. tmux sets the
** terminal's modes again after each wrapper it passes on, the mouse's
** among them, and ghostty asks the compositor for a pointer shape at
** every flip: the thousands of wrappers of one big cover filled
** ghostty's socket and it exited, every window with it. Joined, the
** terminal gets the same bytes in a few wrappers */
static void	put_joined(t_text *out, const char *data, size_t len)
{
	const char	*end;
	const char	*seam;
	size_t		held;

	end = data + len;
	held = 0;
	seam = strstr(data, TMUX_SEAM);
	while (seam != NULL)
	{
		/* a seam is written only to close a wrapper that is full */
		text_putn(out, data, (size_t)(seam - data));
		held += (size_t)(seam - data);
		if (held >= COVER_TMUX_WRAP_CAP)
		{
			text_put(out, TMUX_SEAM);
			held = 0;
		}
		data = seam + strlen(TMUX_SEAM);
		seam = strstr(data, TMUX_SEAM);
	}
	text_putn(out, data, (size_t)(end - data));
}

/* name without its extension, in lower case. False (and nothing useful
** in out) when must_be_image and the extension isn't a picture's */
static bool	copy_stem(char *out, const char *name, bool must_be_image)
{
	const char	*dot;
	size_t		n;
	size_t		i;
	bool		is_image;

	dot = strrchr(name, '.');
	n = strlen(name);
	if (dot != NULL && dot != name)
		n = (size_t)(dot - name);
	if (n > STEM_CAP - 1)
		n = STEM_CAP - 1;
	for (i = 0; i < n; i++)
	{
		out[i] = name[i];
		if (name[i] >= 'A' && name[i] <= 'Z')
			out[i] = (char)(name[i] - 'A' + 'a');
	}
	out[n] = '\0';
	if (!must_be_image)
		return (true);
	/* the extension, letter by letter, against each row */
	is_image = false;
	for (i = 0; dot != NULL && dot != name
		&& i < sizeof(IMAGE_EXTS) / sizeof(IMAGE_EXTS[0]); i++)
	{
		n = 0;
		while (IMAGE_EXTS[i][n] != '\0'
			&& (dot[1 + n] | 0x20) == IMAGE_EXTS[i][n])
			n++;
		if (IMAGE_EXTS[i][n] == '\0' && dot[1 + n] == '\0')
			is_image = true;
	}
	return (is_image);
}

/* the cells the picture takes, never more than the box */
static void	measure(const t_cover_in *in, int32_t *cols, int32_t *rows)
{
	char		head[KITTY_HEAD_CAP];
	const char	*p;

	*cols = in->box.w;
	*rows = in->box.h;
	if (in->kind == COVER_KITTY || in->kind == COVER_KITTY_TMUX)
	{
		snprintf(head, sizeof(head), "%s", in->data);
		*cols = header_number(head, "c=");
		*rows = header_number(head, "r=");
	}
	if (in->kind == COVER_SYMBOLS)
	{
		/* rows: the lines; cols: the first line's letters, a colour
		** code (ESC [ ... m) counting for nothing */
		*rows = 0;
		for (p = in->data; *p != '\0'; p++)
		{
			if (*p == '\n' || p[1] == '\0')
				(*rows)++;
		}
		*cols = 0;
		p = in->data;
		while (*p != '\0' && *p != '\n')
		{
			if (*p == '\033')
				p += strcspn(p, "m");
			else if (((unsigned char)*p & 0xc0) != 0x80)
				(*cols)++;
			if (*p != '\0')
				p++;
		}
	}
	if (*cols <= 0 || *cols > in->box.w)
		*cols = in->box.w;
	if (*rows <= 0 || *rows > in->box.h)
		*rows = in->box.h;
}

/* the number after key in a kitty header ("...,c=20,r=10,..."); 0 when
** the key isn't there */
static int32_t	header_number(const char *head, const char *key)
{
	const char	*at;

	at = strstr(head, key);
	while (at != NULL && at != head && at[-1] != ',' && at[-1] != 'G')
		at = strstr(at + 1, key);
	if (at == NULL || at == head)
		return (0);
	return ((int32_t)strtol(at + strlen(key), NULL, 10));
}
