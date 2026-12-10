/* core/keys/keys.c: key and mouse events from a terminal's bytes.
** core/keys/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "core/keys/keys.h"

typedef struct s_csi_key
{
	char		final;
	int32_t		first;
	int32_t		second;
	uint32_t	code;
}	t_csi_key;

/* ESC [ first ; second final. A row's 0 matches a number that is absent
** (or 1, which terminals send before a modifier) */
/* no screen has a cell past this: a longer number stops growing
** instead of overflowing */
#define NUMBER_MAX 100000

static const t_csi_key	CSI_KEYS[] = {
	{'A', 0, 0, KEYS_UP},
	{'B', 0, 0, KEYS_DOWN},
	{'C', 0, 0, KEYS_RIGHT},
	{'D', 0, 0, KEYS_LEFT},
	{'C', 0, 2, KEYS_SHIFT_RIGHT},
	{'D', 0, 2, KEYS_SHIFT_LEFT},
	{'H', 0, 0, KEYS_HOME},
	{'F', 0, 0, KEYS_END},
	{'~', 1, 0, KEYS_HOME},
	{'~', 4, 0, KEYS_END},
	{'~', 5, 0, KEYS_PAGE_UP},
	{'~', 6, 0, KEYS_PAGE_DOWN},
};

static size_t	read_unit(const unsigned char *s, size_t n,
					t_keys_event *event);
static size_t	read_letter(const unsigned char *s, size_t n,
					t_keys_event *event);
static size_t	read_csi(const unsigned char *s, size_t n,
					t_keys_event *event);
static void		set_mouse(t_keys_event *event, const int32_t *number,
					char final);
static void		set_key(t_keys_event *event, uint32_t code);

void	keys_parse(t_keys *keys, const char *bytes, size_t n,
			t_keys_out *out)
{
	unsigned char	work[KEYS_PENDING_CAP + KEYS_INPUT_CAP];
	size_t			len;
	size_t			at;

	assert(n <= KEYS_INPUT_CAP && "more bytes than one read gives");
	out->count = 0;
	/* 1. what was left waiting, then the new bytes */
	memcpy(work, keys->pending, keys->pending_len);
	memcpy(work + keys->pending_len, bytes, n);
	len = keys->pending_len + n;
	keys->pending_len = 0;
	/* 2. one unit at a time, until the bytes end inside one */
	t_keys_event	event;
	size_t			took;

	at = 0;
	while (at < len)
	{
		took = read_unit(work + at, len - at, &event);
		if (took == 0)
			break ;
		at += took;
		if (event.kind == KEYS_KIND_COUNT)
			continue ;
		if (out->count == KEYS_EVENT_CAP)
		{
			keys->dropped++;
			continue ;
		}
		out->event[out->count] = event;
		out->count++;
	}
	/* 3. keep the unfinished start for the next call */
	if (len - at > KEYS_PENDING_CAP)
	{
		keys->dropped++;
		return ;
	}
	memcpy(keys->pending, work + at, len - at);
	keys->pending_len = len - at;
}

/* fill event from the unit at s and return its bytes; 0 when the unit
** isn't whole yet. event->kind stays KEYS_KIND_COUNT for a unit that
** means nothing here */
static size_t	read_unit(const unsigned char *s, size_t n,
					t_keys_event *event)
{
	event->kind = KEYS_KIND_COUNT;
	event->code = 0;
	event->x = 0;
	event->y = 0;
	if (s[0] != 0x1b)
		return (read_letter(s, n, event));
	if (n >= 2 && s[1] == '[')
		return (read_csi(s, n, event));
	if (n >= 2 && s[1] == 'O')
	{
		if (n < 3)
			return (0);
		if (s[2] == 'A')
			set_key(event, KEYS_UP);
		if (s[2] == 'B')
			set_key(event, KEYS_DOWN);
		if (s[2] == 'C')
			set_key(event, KEYS_RIGHT);
		if (s[2] == 'D')
			set_key(event, KEYS_LEFT);
		if (s[2] == 'H')
			set_key(event, KEYS_HOME);
		if (s[2] == 'F')
			set_key(event, KEYS_END);
		return (3);
	}
	set_key(event, 0x1b);
	return (1);
}

static size_t	read_letter(const unsigned char *s, size_t n,
					t_keys_event *event)
{
	size_t		need;
	size_t		k;
	uint32_t	value;

	need = 1;
	if (s[0] >= 0xc2 && s[0] <= 0xdf)
		need = 2;
	else if (s[0] >= 0xe0 && s[0] <= 0xef)
		need = 3;
	else if (s[0] >= 0xf0 && s[0] <= 0xf4)
		need = 4;
	if (need == 1)
	{
		value = s[0];
		if (s[0] >= 0x80)
			value = 0xfffd;
		set_key(event, value);
		return (1);
	}
	/* the lead byte keeps the bits below its length marker */
	value = s[0] & (0xffu >> (need + 1));
	k = 1;
	while (k < need && k < n && (s[k] & 0xc0) == 0x80)
	{
		value = (value << 6) | (s[k] & 0x3f);
		k++;
	}
	if (k == n && k < need)
		return (0);
	if (k < need)
		value = 0xfffd;
	set_key(event, value);
	return (k);
}

/* s is at ESC [: up to three numbers, then one final byte */
static size_t	read_csi(const unsigned char *s, size_t n,
					t_keys_event *event)
{
	int32_t	number[3];
	size_t	count;
	size_t	i;
	size_t	row;

	number[0] = 0;
	number[1] = 0;
	number[2] = 0;
	count = 0;
	/* 1. parameter bytes (0x30-0x3f) and intermediates (0x20-0x2f) */
	i = 2;
	while (i < n && s[i] >= 0x20 && s[i] <= 0x3f)
	{
		if (s[i] >= '0' && s[i] <= '9' && count < 3
			&& number[count] < NUMBER_MAX)
			number[count] = number[count] * 10 + (s[i] - '0');
		if (s[i] == ';')
			count++;
		i++;
	}
	if (i == n)
		return (0);
	/* 2. the mouse, or a key from the table */
	if (s[2] == '<' && (s[i] == 'M' || s[i] == 'm'))
		set_mouse(event, number, (char)s[i]);
	else
	{
		if (number[0] == 1 && s[i] != '~')
			number[0] = 0;
		for (row = 0; row < sizeof(CSI_KEYS) / sizeof(CSI_KEYS[0]); row++)
		{
			if (CSI_KEYS[row].final == (char)s[i]
				&& CSI_KEYS[row].first == number[0]
				&& CSI_KEYS[row].second == number[1])
				set_key(event, CSI_KEYS[row].code);
		}
	}
	return (i + 1);
}

/* number: buttons, x, y. Bit 6 of the buttons is the wheel, bit 5 means
** "moved", the low two bits are the button (0 = left) */
static void	set_mouse(t_keys_event *event, const int32_t *number,
					char final)
{
	event->x = number[1];
	event->y = number[2];
	if ((number[0] & 64) != 0 && (number[0] & 1) != 0)
		event->kind = KEYS_WHEEL_DOWN;
	else if ((number[0] & 64) != 0)
		event->kind = KEYS_WHEEL_UP;
	else if ((number[0] & 32) != 0 && (number[0] & 3) == 0)
		event->kind = KEYS_DRAG;
	else if ((number[0] & 32) != 0)
		event->kind = KEYS_KIND_COUNT;
	else if (final == 'm')
		event->kind = KEYS_RELEASE;
	else if ((number[0] & 3) == 0)
		event->kind = KEYS_PRESS;
}

static void	set_key(t_keys_event *event, uint32_t code)
{
	event->kind = KEYS_KEY;
	event->code = code;
}
