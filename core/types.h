/* core/types.h: every type that more than one folder reads. Each struct
** has one writer, named above it; the fields are in that folder's
** CONTRACT.md. */
#ifndef TYPES_H
# define TYPES_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>

/* tracks in the queue, and the bytes kept of each one's name */
# define QUEUE_CAP 2000
# define QUEUE_NAME_CAP 160
# define MPV_TEXT_CAP 256
# define MPV_PATH_CAP 4096
# define UI_TOAST_CAP 64
# define KEYS_PENDING_CAP 32

/* writer: whoever made it with text_init, through core/text only */
typedef struct s_text
{
	char	*data;
	size_t	cap;
	size_t	len;
	bool	full;
}	t_text;

/* a rectangle of screen cells; x and y start at 1; w == 0 means absent */
typedef struct s_box
{
	int32_t	x;
	int32_t	y;
	int32_t	w;
	int32_t	h;
}	t_box;

/* writer: core/mpv, from mpv's messages */
typedef struct s_mpv
{
	bool		is_idle;
	bool		is_paused;
	bool		is_muted;
	bool		is_at_end;
	bool		is_gone;
	bool		loops_file;
	bool		loops_queue;
	double		pos_s;
	double		duration_s;
	int32_t		volume_pct;
	int32_t		samplerate_hz;
	int32_t		bitrate_bps;
	uint32_t	seen_mask;
	uint32_t	error_count;
	uint32_t	queue_count;
	uint32_t	queue_dropped;
	int32_t		queue_cur;
	uint64_t	queue_set_hash;
	char		title[MPV_TEXT_CAP];
	char		artist[MPV_TEXT_CAP];
	char		album[MPV_TEXT_CAP];
	char		date[MPV_TEXT_CAP];
	char		codec[MPV_TEXT_CAP];
	char		path[MPV_PATH_CAP];
	char		queue_name[QUEUE_CAP][QUEUE_NAME_CAP];
}	t_mpv;

/* what the player can ask of mpv: one line of text each (core/mpv) */
typedef enum e_mpv_ask
{
	MPV_ASK_TOGGLE,
	MPV_ASK_PLAY,
	MPV_ASK_PAUSE,
	MPV_ASK_SEEK,
	MPV_ASK_SEEK_START,
	MPV_ASK_SEEK_PERCENT,
	MPV_ASK_VOLUME_ADD,
	MPV_ASK_VOLUME_SET,
	MPV_ASK_MUTE,
	MPV_ASK_NEXT,
	MPV_ASK_PREV,
	MPV_ASK_PLAY_INDEX,
	MPV_ASK_LOOP_FILE,
	MPV_ASK_LOOP_QUEUE,
	MPV_ASK_SHUFFLE,
	MPV_ASK_UNSHUFFLE,
	MPV_ASK_STOP,
	MPV_ASK_QUIT,
	MPV_ASK_POS,
	MPV_ASK_COUNT
}	t_mpv_ask;

typedef enum e_keys_kind
{
	KEYS_KEY,
	KEYS_PRESS,
	KEYS_RELEASE,
	KEYS_DRAG,
	KEYS_WHEEL_UP,
	KEYS_WHEEL_DOWN,
	KEYS_KIND_COUNT
}	t_keys_kind;

/* key codes above Unicode's last code point: the keys without a letter */
typedef enum e_keys_code
{
	KEYS_UP = 0x110000,
	KEYS_DOWN,
	KEYS_LEFT,
	KEYS_RIGHT,
	KEYS_SHIFT_LEFT,
	KEYS_SHIFT_RIGHT,
	KEYS_HOME,
	KEYS_END,
	KEYS_PAGE_UP,
	KEYS_PAGE_DOWN,
	KEYS_CODE_COUNT
}	t_keys_code;

/* writer: core/keys. code: a Unicode code point or a t_keys_code (keys
** only); x, y: the cell, from 1 (mouse only) */
typedef struct s_keys_event
{
	t_keys_kind	kind;
	uint32_t	code;
	int32_t		x;
	int32_t		y;
}	t_keys_event;

/* writer: core/keys. The start of a sequence whose end hasn't come yet */
typedef struct s_keys
{
	char		pending[KEYS_PENDING_CAP];
	size_t		pending_len;
	uint32_t	dropped;
}	t_keys;

/* the parts of the screen that take the mouse */
typedef enum e_layout_part
{
	LAYOUT_NONE,
	LAYOUT_BAR,
	LAYOUT_VOLBAR,
	LAYOUT_LIST,
	LAYOUT_PREV,
	LAYOUT_TOGGLE,
	LAYOUT_NEXT,
	LAYOUT_SHUFFLE,
	LAYOUT_REPEAT,
	LAYOUT_MUTE,
	LAYOUT_HINT,
	LAYOUT_PART_COUNT
}	t_layout_part;

/* writer: core/layout */
typedef struct s_layout
{
	bool	is_too_small;
	bool	has_short_labels;
	int32_t	cols;
	int32_t	rows;
	int32_t	cell_ratio_pct;
	int32_t	time_cols;
	t_box	body;
	t_box	cover;
	t_box	info;
	t_box	head;
	t_box	help;
	t_box	time_left;
	t_box	time_right;
	t_box	part[LAYOUT_PART_COUNT];
}	t_layout;

/* writer: core/ui */
typedef struct s_ui
{
	int32_t			sel;
	int32_t			top;
	bool			follows;
	bool			is_shuffled;
	bool			shows_help;
	bool			has_pending_g;
	bool			wants_quit;
	t_layout_part	drag;
	int32_t			click_index;
	uint64_t		click_ms;
	uint64_t		toast_until_ms;
	int32_t			seen_cur;
	uint64_t		seen_set_hash;
	uint32_t		seen_errors;
	char			toast[UI_TOAST_CAP];
}	t_ui;

/* how the terminal can show a picture. KITTY_TMUX: kitty's protocol
** passed through tmux, the picture placed by placeholder letters */
typedef enum e_cover_kind
{
	COVER_OFF,
	COVER_SYMBOLS,
	COVER_KITTY,
	COVER_SIXEL,
	COVER_KITTY_TMUX,
	COVER_KIND_COUNT
}	t_cover_kind;

#endif
