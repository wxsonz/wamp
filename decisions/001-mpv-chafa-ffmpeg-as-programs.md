# 001 mpv plays, chafa and ffmpeg draw the cover: as programs, not code

Status: accepted
Date: 2026-12-11

## Context
A music player needs decoders for every audio format, gapless output to
PipeWire, tag reading, and for covers an image decoder and the kitty and
sixel encoders. SHAPE-6 says to write our own unless the thing is a
standard or too large to own.

## Choice
Three outside programs, each started through `sys/exec` and spoken to
through a pipe or socket; none is linked in:
- `mpv` (required): decodes, plays, reads tags, keeps the queue. We
  speak its JSON IPC (`core/mpv`).
- `chafa` (optional): turns a picture into terminal text.
- `ffmpeg` (optional): takes the picture out of a track.

No library is added: the build needs only libc and libm. This uses
SHAPE-6's exception rather than bending the rule.

## Why
- Size: audio decoding and output is hundreds of thousands of lines we
  could never own; mpv is installed already and is what the old yazi
  plugin used.
- As programs, not libraries (libmpv, libchafa): the contract is text
  we can record and replay in tests, a crash in one can't take the
  player down, and a missing optional one costs a feature, not a build.
- What we pay: mpv's IPC is asynchronous, so the screen shows a key's
  effect one round trip later (under a millisecond on a local socket),
  and cover art needs a process start per track (chafa: about 50 ms for
  a 600 px cover, measured here with `time chafa`).
- Found by experiment (PROOF-8), pinned in `core/mpv` B3: `loadlist`'s
  index argument does not choose the start entry. Setting
  `playlist-start N` before `loadlist` does, on mpv 0.37 and 0.42, at
  startup and while playing (40 runs of 40 on each). Setting
  `playlist-pos N` after it works on 0.42 but plays entry 0 on a 0.37
  that is still starting up (25 runs of 25).
