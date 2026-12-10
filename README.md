# wamp

A tiny terminal music player. Point it at a song and it plays: vim keys,
a mouse that works, real cover art. Nothing else.

![wamp playing an album in a terminal](docs/wamp.png)

[![check](https://github.com/wxsonz/wamp/actions/workflows/check.yml/badge.svg)](https://github.com/wxsonz/wamp/actions/workflows/check.yml)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

```sh
wamp song.flac        # play it here; the rest of its folder is the queue
./song.flac           # the same, with the bash hook
wamp album/           # play a folder
wamp open song.flac   # in a floating terminal window instead
wamp ctl next         # control it from a script or a key binding
```

No library, no database, no daemon, no config file. [mpv](https://mpv.io)
plays the audio; wamp is about 5,000 lines of C that draw it and listen
to your keys. Quit wamp and the music stops; nothing is left running.

## Keys

| Key | Does |
|---|---|
| `space` | play / pause |
| `h` `l` · `H` `L` | seek 5 s · 30 s |
| `0` · `1`-`9` | start of the track · jump to 10-90 % |
| `j` `k` · `gg` `G` · `enter` | move in the queue · play the highlighted track |
| `n` `N` | next / previous track |
| `-` `+` · `m` | volume · mute |
| `r` · `s` | repeat (off, all, one) · shuffle |
| `?` · `q` | show the keys · quit |

Mouse: click or drag the progress and volume bars, click the buttons,
double-click a track, scroll for volume.

## Install

Needs `mpv`. Optional: `chafa` and `ffmpeg` for cover art, `ghostty` or
`foot` for `wamp open`.

```sh
git clone https://github.com/wxsonz/wamp.git && cd wamp
make install          # to ~/.local/bin (PREFIX= to change)
```

`./song.flac` at the prompt, with Tab completion (bash):

```sh
echo 'source ~/.local/share/wamp/wamp.bash' >> ~/.bashrc
```

Enter on a song in [yazi](https://yazi-rs.github.io) (`yazi.toml`):

```toml
[opener]
play = [{ run = 'wamp %s', block = true, desc = "Play" }]

[open]
prepend_rules = [{ mime = "audio/*", use = "play" }]
```

Covers are real pictures in ghostty and kitty (also inside tmux, with
`set -g allow-passthrough on`), sixel in foot, coloured blocks elsewhere.

## Scripting

`wamp ctl` takes `toggle` `play` `pause` `next` `prev` `stop` `quit`
`mute` `shuffle`, `seek N`, `seekpct N`, `vol N` and `status [--json]`:

```sh
$ wamp ctl status
playing	Night Bus	1:22/3:34	vol 50%
```

## Develop

```sh
make check    # gcc and clang with -Werror, every test, ASan/UBSan
```

Pure logic lives in `core/` (no I/O), the machine in `sys/`, the command
in `cli/`. Every folder has a `CONTRACT.md` that says what it does, and
every behaviour in it has a test. Start with [AGENTS.md](AGENTS.md).

## License

[MIT](LICENSE)
