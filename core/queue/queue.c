/* core/queue/queue.c: which of a folder's files play, in what order.
** core/queue/CONTRACT.md */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "core/queue/queue.h"

/* what mpv plays that is sound only; a video container is left to the
** user's own choice of opener */
static const char *const	AUDIO_EXTS[] = {
	"mp3", "flac", "ogg", "oga", "opus", "m4a", "m4b", "aac", "wav", "wv",
	"ape", "aiff", "aif", "wma", "mka", "tta", "dsf", "dff", "mpc", "ac3",
	"spx", "caf",
};

static int	compare_names(const void *a, const void *b);
static int	compare_natural(const char *a, const char *b);
static bool	is_digit(char c);
static char	lower(char c);

void	queue_build(t_queue *out, const t_queue_in *in)
{
	const char	*audio[QUEUE_INPUT_CAP];
	uint32_t	total;
	uint32_t	chosen_at;
	uint32_t	first;
	uint32_t	i;

	assert(in->count <= QUEUE_INPUT_CAP && "more names than a listing");
	out->count = 0;
	out->start = 0;
	out->dropped = 0;
	/* 1. keep the audio files, in the order a person expects */
	total = 0;
	for (i = 0; i < in->count; i++)
	{
		if (queue_is_audio(in->names[i]))
		{
			audio[total] = in->names[i];
			total++;
		}
	}
	qsort(audio, total, sizeof(audio[0]), compare_names);
	/* 2. find the chosen file; one that isn't audio plays alone */
	chosen_at = 0;
	if (in->chosen != NULL)
	{
		while (chosen_at < total
			&& strcmp(audio[chosen_at], in->chosen) != 0)
			chosen_at++;
		if (chosen_at == total)
		{
			out->name[0] = in->chosen;
			out->count = 1;
			return ;
		}
	}
	/* 3. too many: keep the stretch that holds the chosen file */
	first = 0;
	if (total > QUEUE_CAP)
	{
		out->dropped = total - QUEUE_CAP;
		first = chosen_at;
		if (first > total - QUEUE_CAP)
			first = total - QUEUE_CAP;
		total = QUEUE_CAP;
	}
	for (i = 0; i < total; i++)
		out->name[i] = audio[first + i];
	out->count = total;
	out->start = chosen_at - first;
}

bool	queue_is_audio(const char *name)
{
	const char	*dot;
	size_t		row;
	size_t		i;

	dot = strrchr(name, '.');
	if (dot == NULL || dot == name)
		return (false);
	for (row = 0; row < sizeof(AUDIO_EXTS) / sizeof(AUDIO_EXTS[0]); row++)
	{
		i = 0;
		while (AUDIO_EXTS[row][i] != '\0'
			&& lower(dot[1 + i]) == AUDIO_EXTS[row][i])
			i++;
		if (AUDIO_EXTS[row][i] == '\0' && dot[1 + i] == '\0')
			return (true);
	}
	return (false);
}

static int	compare_names(const void *a, const void *b)
{
	return (compare_natural(*(const char *const *)a,
			*(const char *const *)b));
}

/* "2 - b" before "10 - a": a run of digits compares as a number, the
** rest letter by letter without case. Equal that way: plain byte order,
** so the order is always the same */
static int	compare_natural(const char *a, const char *b)
{
	size_t	i;
	size_t	j;
	size_t	len_a;
	size_t	len_b;
	int		diff;

	i = 0;
	j = 0;
	while (a[i] != '\0' && b[j] != '\0')
	{
		if (!is_digit(a[i]) || !is_digit(b[j]))
		{
			if (lower(a[i]) != lower(b[j]))
				return ((unsigned char)lower(a[i])
					- (unsigned char)lower(b[j]));
			i++;
			j++;
			continue ;
		}
		/* without its leading zeros, the longer number is the bigger */
		while (a[i] == '0')
			i++;
		while (b[j] == '0')
			j++;
		len_a = 0;
		while (is_digit(a[i + len_a]))
			len_a++;
		len_b = 0;
		while (is_digit(b[j + len_b]))
			len_b++;
		if (len_a != len_b)
			return ((len_a > len_b) - (len_a < len_b));
		diff = strncmp(a + i, b + j, len_a);
		if (diff != 0)
			return (diff);
		i += len_a;
		j += len_b;
	}
	if (a[i] != b[j])
		return ((a[i] != '\0') - (b[j] != '\0'));
	return (strcmp(a, b));
}

static bool	is_digit(char c)
{
	return (c >= '0' && c <= '9');
}

static char	lower(char c)
{
	if (c >= 'A' && c <= 'Z')
		return ((char)(c - 'A' + 'a'));
	return (c);
}
