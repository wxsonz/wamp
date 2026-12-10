# CONTRACT: sys/files/

## Job
Lists a folder's files and reads and writes small files whole.

## Owns
- `sys/files/`; the memory of a `t_files_list` until `files_list_free`.

## Publishes (`sys/files/files.h`)
- `bool files_list(t_files_list *out, const char *dir)`: the names of
  the files in `dir`, in no order. Not its folders, not hidden entries.
- `void files_list_free(t_files_list *list)`: also after a failed list.
- `bool files_write(const char *path, const char *data, size_t n)`:
  through a temporary file and a rename.
- `bool files_read(const char *path, char *out, size_t cap)`: at most
  `cap - 1` bytes, NUL-terminated; `out` is empty on failure.
- `bool files_is_dir(const char *path)`
- `bool files_resolve(const char *path, char *out, size_t cap)`: the
  absolute path with links followed; false when it doesn't exist.

## Behaviours
- **B1** More than `FILES_LIST_CAP` names, or more than
  `FILES_NAMES_CAP` bytes of them: the rest are counted in `dropped`.
- **B2** A folder that can't be read: false, and nothing to free.
- **B3** A failed write leaves the old file as it was and no temporary
  file behind.

(Exercised by the two scripts in `tests/`; B1 and B3 have no test of
their own.)
