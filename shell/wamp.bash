# shell/wamp.bash: at a bash prompt, a song's path is a command:
# `./song.flac` plays it in this terminal. Source this from ~/.bashrc.
# shell/CONTRACT.md

[[ $- == *i* ]] || return 0

# Enter. A line that is only the path of one audio file gets
# `wamp` put in front; any other line is left exactly as typed.
__wamp_enter()
{
	local path=$READLINE_LINE

	# 1. the line as the one word bash would read: blanks off both
	#    ends, then one pair of quotes off, or the backslashes
	path=${path#"${path%%[![:space:]]*}"}
	path=${path%"${path##*[![:space:]]}"}
	case $path in
		\'*\' | \"*\") path=${path:1:${#path}-2} ;;
		*) path=${path//\\/} ;;
	esac
	path=${path/#\~\//$HOME/}
	# 2. not a file, so a command like any other: leave it
	[[ $path != -* && -f $path ]] || return 0
	# 3. a song: play it
	if wamp audio "$path" >/dev/null 2>&1; then
		READLINE_LINE="wamp $READLINE_LINE"
		READLINE_POINT=${#READLINE_LINE}
	fi
}

# Tab on a line's first word. bash offers commands, or for a word with
# a slash, programs and folders. This offers the same, and songs.
__wamp_first_word()
{
	local word=$2
	local file
	local files

	COMPREPLY=()
	files=$(compgen -f -- "$word")
	# 1. no slash: commands, as always; songs only if no command fits
	if [[ $word != */* ]]; then
		mapfile -t COMPREPLY < <(compgen -c -- "$word")
		[[ ${#COMPREPLY[@]} -gt 0 || -z $word ]] && return 0
	fi
	# 2. a path: folders and programs, as always
	compopt -o filenames
	while IFS= read -r file; do
		[[ $word == */* && -x ${file/#\~\//$HOME/} ]] && COMPREPLY+=("$file")
	done <<< "$files"
	# 3. and the songs
	[[ -z $files ]] && return 0
	mapfile -t -O "${#COMPREPLY[@]}" COMPREPLY \
		< <(wamp audio <<< "$files" 2>/dev/null)
}

# Enter = look at the line, then bash's own accept-line. Enter is a
# return (C-m) when typed at the prompt and a newline (C-j) when it was
# typed ahead, while the command before was still running.
bind -x '"\C-x\C-]w": __wamp_enter'
bind '"\C-x\C-]a": accept-line'
bind '"\C-m": "\C-x\C-]w\C-x\C-]a"'
bind '"\C-j": "\C-x\C-]w\C-x\C-]a"'
complete -I -F __wamp_first_word
