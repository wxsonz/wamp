/* core/mpv/mpv.c: mpv's JSON IPC: its messages in, asks out.
** core/mpv/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "core/json/json.h"
#include "core/mpv/mpv.h"
#include "core/text/text.h"

/* the reply to MPV_ASK_POS carries this id */
#define POS_REQUEST_ID 1

typedef enum e_prop
{
	PROP_PAUSE,
	PROP_DURATION,
	PROP_VOLUME,
	PROP_MUTE,
	PROP_TITLE,
	PROP_ARTIST,
	PROP_ALBUM,
	PROP_DATE,
	PROP_QUEUE,
	PROP_PATH,
	PROP_LOOP_FILE,
	PROP_LOOP_QUEUE,
	PROP_IDLE,
	PROP_AT_END,
	PROP_CODEC,
	PROP_SAMPLERATE,
	PROP_BITRATE,
	PROP_COUNT
}	t_prop;

/* mpv's names; by-key lookups don't care about the tag's letter case */
static const char *const	PROP_NAMES[PROP_COUNT] = {
	[PROP_PAUSE] = "pause",
	[PROP_DURATION] = "duration",
	[PROP_VOLUME] = "volume",
	[PROP_MUTE] = "mute",
	[PROP_TITLE] = "media-title",
	[PROP_ARTIST] = "metadata/by-key/artist",
	[PROP_ALBUM] = "metadata/by-key/album",
	[PROP_DATE] = "metadata/by-key/date",
	[PROP_QUEUE] = "playlist",
	[PROP_PATH] = "path",
	[PROP_LOOP_FILE] = "loop-file",
	[PROP_LOOP_QUEUE] = "loop-playlist",
	[PROP_IDLE] = "idle-active",
	[PROP_AT_END] = "eof-reached",
	[PROP_CODEC] = "audio-codec-name",
	[PROP_SAMPLERATE] = "audio-params/samplerate",
	[PROP_BITRATE] = "audio-bitrate",
};

typedef enum e_value
{
	VALUE_NONE,
	VALUE_WHOLE,
	VALUE_REAL,
	VALUE_LOOP,
	VALUE_COUNT
}	t_value;

typedef struct s_ask_row
{
	const char	*head;
	t_value		value;
	const char	*tail;
}	t_ask_row;

/* one line per ask: head, the value in its form, tail */
static const t_ask_row	ASKS[MPV_ASK_COUNT] = {
	[MPV_ASK_TOGGLE] = {"{\"command\":[\"cycle\",\"pause\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_PLAY] = {"{\"command\":[\"set_property\",\"pause\",false]}",
		VALUE_NONE, ""},
	[MPV_ASK_PAUSE] = {"{\"command\":[\"set_property\",\"pause\",true]}",
		VALUE_NONE, ""},
	[MPV_ASK_SEEK] = {"{\"command\":[\"seek\",",
		VALUE_REAL, ",\"relative\"]}"},
	[MPV_ASK_SEEK_START] = {"{\"command\":[\"seek\",0,\"absolute\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_SEEK_PERCENT] = {"{\"command\":[\"seek\",",
		VALUE_REAL, ",\"absolute-percent\"]}"},
	[MPV_ASK_VOLUME_ADD] = {"{\"command\":[\"add\",\"volume\",",
		VALUE_WHOLE, "]}"},
	[MPV_ASK_VOLUME_SET] = {"{\"command\":[\"set_property\",\"volume\",",
		VALUE_WHOLE, "]}"},
	[MPV_ASK_MUTE] = {"{\"command\":[\"cycle\",\"mute\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_NEXT] = {"{\"command\":[\"playlist-next\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_PREV] = {"{\"command\":[\"playlist-prev\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_PLAY_INDEX] = {"{\"command\":[\"playlist-play-index\",",
		VALUE_WHOLE, "]}"},
	[MPV_ASK_LOOP_FILE] = {"{\"command\":[\"set_property\",\"loop-file\",",
		VALUE_LOOP, "]}"},
	[MPV_ASK_LOOP_QUEUE] = {
		"{\"command\":[\"set_property\",\"loop-playlist\",",
		VALUE_LOOP, "]}"},
	[MPV_ASK_SHUFFLE] = {"{\"command\":[\"playlist-shuffle\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_UNSHUFFLE] = {"{\"command\":[\"playlist-unshuffle\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_STOP] = {"{\"command\":[\"stop\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_QUIT] = {"{\"command\":[\"quit\"]}",
		VALUE_NONE, ""},
	[MPV_ASK_POS] = {"{\"command\":[\"get_property\",\"time-pos\"],"
		"\"request_id\":1}", VALUE_NONE, ""},
};

static void		apply_prop(t_mpv *mpv, t_prop prop, const char *data);
static void		apply_queue(t_mpv *mpv, const char *data);
static void		copy_name(char *out, const char *path);
static bool		is_on(const char *data);
static int32_t	whole(const char *data);
static uint64_t	hash_text(const char *s);

void	mpv_init(t_mpv *mpv)
{
	memset(mpv, 0, sizeof(*mpv));
	mpv->is_idle = true;
	mpv->queue_cur = -1;
}

void	mpv_apply(t_mpv *mpv, const char *line)
{
	char	event[32];
	char	text[64];
	double	number;

	json_get_text(json_find(line, "event"), event, sizeof(event));
	/* 1. a property changed: find which, mirror it */
	if (strcmp(event, "property-change") == 0)
	{
		size_t	prop;

		json_get_text(json_find(line, "name"), text, sizeof(text));
		for (prop = 0; prop < PROP_COUNT; prop++)
		{
			if (strcmp(text, PROP_NAMES[prop]) == 0)
			{
				apply_prop(mpv, (t_prop)prop, json_find(line, "data"));
				mpv->seen_mask |= 1u << prop;
			}
		}
	}
	/* 2. the two events that are not properties */
	if (strcmp(event, "shutdown") == 0)
		mpv->is_gone = true;
	if (strcmp(event, "end-file") == 0)
	{
		json_get_text(json_find(line, "reason"), text, sizeof(text));
		if (strcmp(text, "error") == 0)
			mpv->error_count++;
	}
	/* 3. the answer to "where are you in the track?" */
	if (event[0] == '\0'
		&& json_get_number(json_find(line, "request_id"), &number)
		&& number == POS_REQUEST_ID
		&& json_get_number(json_find(line, "data"), &number))
		mpv->pos_s = number;
}

bool	mpv_is_synced(const t_mpv *mpv)
{
	return (mpv->seen_mask == (1u << PROP_COUNT) - 1);
}

void	mpv_ask_observe(t_text *out)
{
	size_t	prop;

	for (prop = 0; prop < PROP_COUNT; prop++)
		text_putf(out, "{\"command\":[\"observe_property\",%zu,\"%s\"]}\n",
			prop + 1, PROP_NAMES[prop]);
}

void	mpv_ask(t_text *out, t_mpv_ask ask, double value)
{
	assert(ask < MPV_ASK_COUNT && "not an ask");
	text_put(out, ASKS[ask].head);
	switch (ASKS[ask].value)
	{
	case VALUE_NONE:
		break ;
	case VALUE_WHOLE:
		text_putf(out, "%d", (int)value);
		break ;
	case VALUE_REAL:
		text_putf(out, "%.3f", value);
		break ;
	case VALUE_LOOP:
		if (value != 0)
			text_put(out, "\"inf\"");
		else
			text_put(out, "\"no\"");
		break ;
	case VALUE_COUNT:
		break ;
	}
	text_put(out, ASKS[ask].tail);
	text_put(out, "\n");
}

void	mpv_ask_load(t_text *out, const char *list_path, int32_t start)
{
	/* the start is said before the list: said after it (playlist-pos),
	** an mpv that is still starting up plays entry 0 (measured on mpv
	** 0.37: 25 times of 25; decisions/001) */
	text_putf(out, "{\"command\":[\"set_property\",\"playlist-start\",%d]}\n",
		start);
	text_put(out, "{\"command\":[\"loadlist\",");
	text_put_json(out, list_path);
	text_put(out, ",\"replace\"]}\n");
	mpv_ask(out, MPV_ASK_PLAY, 0);
}

/* data is NULL when mpv sent none: the property is not there now */
static void	apply_prop(t_mpv *mpv, t_prop prop, const char *data)
{
	double	number;

	number = 0;
	switch (prop)
	{
	case PROP_PAUSE:
		mpv->is_paused = json_is_true(data);
		break ;
	case PROP_DURATION:
		json_get_number(data, &number);
		mpv->duration_s = number;
		break ;
	case PROP_VOLUME:
		mpv->volume_pct = whole(data);
		break ;
	case PROP_MUTE:
		mpv->is_muted = json_is_true(data);
		break ;
	case PROP_TITLE:
		json_get_text(data, mpv->title, sizeof(mpv->title));
		break ;
	case PROP_ARTIST:
		json_get_text(data, mpv->artist, sizeof(mpv->artist));
		break ;
	case PROP_ALBUM:
		json_get_text(data, mpv->album, sizeof(mpv->album));
		break ;
	case PROP_DATE:
		json_get_text(data, mpv->date, sizeof(mpv->date));
		break ;
	case PROP_QUEUE:
		apply_queue(mpv, data);
		break ;
	case PROP_PATH:
		json_get_text(data, mpv->path, sizeof(mpv->path));
		mpv->pos_s = 0;
		break ;
	case PROP_LOOP_FILE:
		mpv->loops_file = is_on(data);
		break ;
	case PROP_LOOP_QUEUE:
		mpv->loops_queue = is_on(data);
		break ;
	case PROP_IDLE:
		mpv->is_idle = json_is_true(data);
		break ;
	case PROP_AT_END:
		mpv->is_at_end = json_is_true(data);
		break ;
	case PROP_CODEC:
		json_get_text(data, mpv->codec, sizeof(mpv->codec));
		break ;
	case PROP_SAMPLERATE:
		mpv->samplerate_hz = whole(data);
		break ;
	case PROP_BITRATE:
		mpv->bitrate_bps = whole(data);
		break ;
	case PROP_COUNT:
		break ;
	}
}

static void	apply_queue(t_mpv *mpv, const char *data)
{
	char		path[MPV_PATH_CAP];
	const char	*item;

	mpv->queue_count = 0;
	mpv->queue_dropped = 0;
	mpv->queue_cur = -1;
	mpv->queue_set_hash = 0;
	item = json_next(data, NULL);
	while (item != NULL)
	{
		json_get_text(json_find(item, "filename"), path, sizeof(path));
		/* a sum: the same files hash the same in any order */
		mpv->queue_set_hash += hash_text(path);
		if (mpv->queue_count == QUEUE_CAP)
			mpv->queue_dropped++;
		else
		{
			copy_name(mpv->queue_name[mpv->queue_count], path);
			if (json_is_true(json_find(item, "current")))
				mpv->queue_cur = (int32_t)mpv->queue_count;
			mpv->queue_count++;
		}
		item = json_next(data, item);
	}
}

/* "/music/03 - Song.flac" is shown as "03 - Song" */
static void	copy_name(char *out, const char *path)
{
	const char	*base;
	const char	*dot;
	size_t		n;

	base = strrchr(path, '/');
	if (base == NULL)
		base = path;
	else
		base++;
	dot = strrchr(base, '.');
	n = strlen(base);
	if (dot != NULL && dot != base)
		n = (size_t)(dot - base);
	if (n > QUEUE_NAME_CAP - 1)
	{
		/* cut between letters: step back off any continuation byte */
		n = QUEUE_NAME_CAP - 1;
		while (n > 0 && ((unsigned char)base[n] & 0xc0) == 0x80)
			n--;
	}
	memcpy(out, base, n);
	out[n] = '\0';
}

/* loop-file and loop-playlist are "inf", a count, true, false or "no" */
static bool	is_on(const char *data)
{
	char	text[8];
	double	number;

	if (json_get_number(data, &number))
		return (number > 0);
	if (json_get_text(data, text, sizeof(text)))
		return (strcmp(text, "inf") == 0);
	return (json_is_true(data));
}

static int32_t	whole(const char *data)
{
	double	number;

	if (!json_get_number(data, &number))
		return (0);
	if (number < 0 || number > 2000000000.0)
		return (0);
	return ((int32_t)(number + 0.5));
}

/* FNV-1a */
static uint64_t	hash_text(const char *s)
{
	uint64_t	hash;
	size_t		i;

	hash = 14695981039346656037ull;
	for (i = 0; s[i] != '\0'; i++)
	{
		hash ^= (unsigned char)s[i];
		hash *= 1099511628211ull;
	}
	return (hash);
}
