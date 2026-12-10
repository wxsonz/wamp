/* sys/files/files.h: folders listed, small files read and written.
** sys/files/CONTRACT.md */
#ifndef FILES_H
# define FILES_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>

/* as many names as core/queue takes (QUEUE_INPUT_CAP), and their bytes */
# define FILES_LIST_CAP 4096
# define FILES_NAMES_CAP 1048576

typedef struct s_files_list
{
	const char	**name;
	char		*bytes;
	uint32_t	count;
	uint32_t	dropped;
}	t_files_list;

bool	files_list(t_files_list *out, const char *dir);
void	files_list_free(t_files_list *list);
bool	files_write(const char *path, const char *data, size_t n);
bool	files_read(const char *path, char *out, size_t cap);
bool	files_is_dir(const char *path);
bool	files_resolve(const char *path, char *out, size_t cap);

#endif
