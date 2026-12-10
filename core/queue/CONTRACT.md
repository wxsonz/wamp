# CONTRACT: core/queue/

## Job
Decides which of a folder's files play, in what order, starting where.

## Owns
- `core/queue/`. A `t_queue` holds pointers into the caller's names: it
  lives as long as they do.

## Publishes (`core/queue/queue.h`)
- `void queue_build(t_queue *out, const t_queue_in *in)`: `in->names` is
  one folder's file names (at most `QUEUE_INPUT_CAP`), `in->chosen` the
  one the user picked, or NULL for "the whole folder".
- `bool queue_is_audio(const char *name)`: by extension, any letter case.
- `t_queue`: `name[]` in play order, `count`, `start` (the index to play
  first), `dropped` (audio files left out because the queue was full).

## Uses
- `core/types.h`: `QUEUE_CAP`

## Behaviours (one test each)
- **B1** The audio files come out in natural order: numbers by value
  (`2 - b` before `10 - a`), letters without regard to case. `start` is
  the chosen file's place. With no chosen file, `start` is 0.
- **B2** Files that are not audio are left out. A chosen file that is not
  audio plays alone: `count` 1, `start` 0. A folder with no audio and no
  chosen file gives `count` 0.
- **B3** With more than `QUEUE_CAP` audio files, the queue keeps
  `QUEUE_CAP` of them in one stretch that holds the chosen file, and
  `dropped` counts the rest.

## Rules here
- core: no I/O, no malloc, no globals. The listing comes from `sys/files`.

## Done when
- `ctest --test-dir build -R '^core/queue/'` and `make check` pass
