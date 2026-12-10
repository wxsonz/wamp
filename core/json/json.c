/* core/json/json.c: values read out of one JSON message. Input comes
** from another program, so every walk stops at the NUL.
** core/json/CONTRACT.md */
#include <stdlib.h>
#include <string.h>
#include "core/json/json.h"
#include "core/text/text.h"

static const char	*skip_space(const char *p);
static const char	*skip_string(const char *p);
static const char	*skip_value(const char *p);
static bool			read_hex4(const char *p, uint32_t *out);
static size_t		read_escape(const char *p, uint32_t *cp);

const char	*json_find(const char *object, const char *key)
{
	const char	*p;
	size_t		key_len;
	bool		is_match;

	if (object == NULL)
		return (NULL);
	key_len = strlen(key);
	p = skip_space(object);
	if (*p != '{')
		return (NULL);
	p = skip_space(p + 1);
	while (*p == '"')
	{
		is_match = (strncmp(p + 1, key, key_len) == 0
				&& p[1 + key_len] == '"');
		p = skip_string(p);
		if (p == NULL)
			return (NULL);
		p = skip_space(p);
		if (*p != ':')
			return (NULL);
		p = skip_space(p + 1);
		if (is_match)
			return (p);
		p = skip_value(p);
		if (p == NULL)
			return (NULL);
		p = skip_space(p);
		if (*p != ',')
			return (NULL);
		p = skip_space(p + 1);
	}
	return (NULL);
}

const char	*json_next(const char *array, const char *item)
{
	const char	*p;

	if (array == NULL)
		return (NULL);
	/* 1. the first item: right after the opening bracket */
	if (item == NULL)
	{
		p = skip_space(array);
		if (*p != '[')
			return (NULL);
		p = skip_space(p + 1);
		if (*p == ']' || *p == '\0' || skip_value(p) == NULL)
			return (NULL);
		return (p);
	}
	/* 2. the one after item: past its value and one comma */
	p = skip_value(item);
	if (p == NULL)
		return (NULL);
	p = skip_space(p);
	if (*p != ',')
		return (NULL);
	p = skip_space(p + 1);
	if (*p == '\0' || skip_value(p) == NULL)
		return (NULL);
	return (p);
}

bool	json_get_text(const char *value, char *out, size_t cap)
{
	t_text		text;
	const char	*p;
	uint32_t	cp;
	size_t		took;

	text = text_init(out, cap);
	if (value == NULL || *value != '"')
		return (false);
	p = value + 1;
	while (*p != '\0' && *p != '"')
	{
		/* a code point is at most 4 bytes: stop before one is split */
		if ((*p & 0xc0) != 0x80 && text.len + 5 > cap)
			break ;
		if (*p != '\\')
		{
			text_putn(&text, p, 1);
			p++;
		}
		else
		{
			took = read_escape(p, &cp);
			text_put_cp(&text, cp);
			p += took;
		}
	}
	return (true);
}

bool	json_get_number(const char *value, double *out)
{
	char	*end;

	if (value == NULL)
		return (false);
	if (*value != '-' && (*value < '0' || *value > '9'))
		return (false);
	*out = strtod(value, &end);
	return (end != value);
}

bool	json_is_true(const char *value)
{
	return (value != NULL && strncmp(value, "true", 4) == 0);
}

static const char	*skip_space(const char *p)
{
	while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
		p++;
	return (p);
}

/* p is at an opening quote: the byte after the closing one, or NULL */
static const char	*skip_string(const char *p)
{
	p++;
	while (*p != '\0' && *p != '"')
	{
		if (*p == '\\' && p[1] != '\0')
			p++;
		p++;
	}
	if (*p != '"')
		return (NULL);
	return (p + 1);
}

/* the byte after the value at p, or NULL when the value never ends */
static const char	*skip_value(const char *p)
{
	int32_t	depth;

	if (*p == '"')
		return (skip_string(p));
	/* 1. a number or a word ends where the next piece of syntax starts */
	if (*p != '{' && *p != '[')
	{
		while (*p != '\0' && *p != ',' && *p != '}' && *p != ']'
			&& skip_space(p) == p)
			p++;
		return (p);
	}
	/* 2. an object or array ends at the bracket that closes the first */
	depth = 0;
	while (*p != '\0')
	{
		if (*p == '"')
		{
			p = skip_string(p);
			if (p == NULL)
				return (NULL);
			continue ;
		}
		if (*p == '{' || *p == '[')
			depth++;
		if (*p == '}' || *p == ']')
			depth--;
		p++;
		if (depth == 0)
			return (p);
	}
	return (NULL);
}

static bool	read_hex4(const char *p, uint32_t *out)
{
	size_t		i;
	uint32_t	value;
	uint32_t	digit;

	value = 0;
	for (i = 0; i < 4; i++)
	{
		if (p[i] >= '0' && p[i] <= '9')
			digit = (uint32_t)(p[i] - '0');
		else if (p[i] >= 'a' && p[i] <= 'f')
			digit = (uint32_t)(p[i] - 'a' + 10);
		else if (p[i] >= 'A' && p[i] <= 'F')
			digit = (uint32_t)(p[i] - 'A' + 10);
		else
			return (false);
		value = (value << 4) | digit;
	}
	*out = value;
	return (true);
}

/* p is at a backslash: the code point it stands for, and its bytes. An
** escape that is cut short or unknown becomes U+FFFD */
static size_t	read_escape(const char *p, uint32_t *cp)
{
	static const char	NAMES[] = "\"\\/bfnrt";
	static const char	VALUES[] = "\"\\/\b\f\n\r\t";
	const char			*name;
	uint32_t			low;

	*cp = 0xfffd;
	if (p[1] == '\0')
		return (1);
	if (p[1] != 'u')
	{
		name = strchr(NAMES, p[1]);
		if (name != NULL)
			*cp = (unsigned char)VALUES[name - NAMES];
		return (2);
	}
	if (!read_hex4(p + 2, cp))
	{
		*cp = 0xfffd;
		return (2);
	}
	/* a high surrogate and the low one after it are one code point */
	if (*cp >= 0xd800 && *cp <= 0xdbff && p[6] == '\\' && p[7] == 'u'
		&& read_hex4(p + 8, &low) && low >= 0xdc00 && low <= 0xdfff)
	{
		*cp = 0x10000 + ((*cp - 0xd800) << 10) + (low - 0xdc00);
		return (12);
	}
	if (*cp >= 0xd800 && *cp <= 0xdfff)
		*cp = 0xfffd;
	return (6);
}
