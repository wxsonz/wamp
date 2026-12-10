/* cli/main.c: the wiring: which part of the command runs.
** cli/CONTRACT.md */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cli/cli.h"
#include "sys/exec/exec.h"

static const char	USAGE[] =
	"wamp: a small terminal music player (mpv plays, this draws)\n"
	"\n"
	"  wamp FILE|DIR ...       play here, in this terminal\n"
	"  wamp open FILE ...      play in a floating terminal window;\n"
	"                          a player that is open takes the files\n"
	"  wamp ctl WORD [N]       tell the open player:\n"
	"      toggle play pause next prev stop quit mute shuffle\n"
	"      seek <seconds>   seekpct <0-100>   vol <change>\n"
	"      status [--json]\n"
	"  wamp audio [NAME ...]   print the names that are audio files\n"
	"                          (names on stdin when none are given)\n"
	"\n"
	"One file queues the rest of its folder after it. Several files, or\n"
	"a folder, play as given. In the player, ? shows the keys.\n"
	"With shell/wamp.bash sourced, ./song.flac at the prompt plays.\n";

int	main(int argc, char **argv)
{
	if (argc >= 2 && (strcmp(argv[1], "-h") == 0
			|| strcmp(argv[1], "--help") == 0
			|| strcmp(argv[1], "help") == 0))
	{
		fputs(USAGE, stdout);
		return (CLI_OK);
	}
	if (argc >= 2 && strcmp(argv[1], "open") == 0)
		return (cli_open(argc - 2, argv + 2));
	if (argc >= 2 && strcmp(argv[1], "ctl") == 0)
		return (cli_ctl(argc - 2, argv + 2));
	if (argc >= 2 && strcmp(argv[1], "audio") == 0)
		return (cli_audio(argc - 2, argv + 2));
	if (argc >= 2 && strcmp(argv[1], "resume") == 0)
		return (cli_resume(argc - 2, argv + 2));
	return (cli_play(argc - 1, argv + 1));
}

/* mpv is the one program the player can't do without; says so */
bool	cli_has_mpv(void)
{
	if (exec_has("mpv"))
		return (true);
	cli_say("mpv is not installed (it plays the audio)");
	return (false);
}

/* one line on stderr, with the program's name in front */
void	cli_say(const char *fmt, ...)
{
	va_list	args;

	fputs("wamp: ", stderr);
	va_start(args, fmt);
	vfprintf(stderr, fmt, args);
	va_end(args);
	fputc('\n', stderr);
}
