/* sys/files/files.c: folders listed, small files read and written.
** sys/files/CONTRACT.md */
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "sys/files/files.h"

bool	files_list(t_files_list *out, const char *dir)
{
	DIR				*handle;
	struct dirent	*entry;
	size_t			used;
	size_t			len;

	memset(out, 0, sizeof(*out));
	handle = opendir(dir);
	out->name = malloc(FILES_LIST_CAP * sizeof(out->name[0]));
	out->bytes = malloc(FILES_NAMES_CAP);
	if (handle == NULL || out->name == NULL || out->bytes == NULL)
	{
		if (handle != NULL)
			closedir(handle);
		files_list_free(out);
		return (false);
	}
	used = 0;
	entry = readdir(handle);
	while (entry != NULL)
	{
		len = strlen(entry->d_name) + 1;
		/* hidden files and folders are nobody's music or cover */
		if (entry->d_name[0] != '.' && entry->d_type != DT_DIR)
		{
			if (out->count == FILES_LIST_CAP
				|| used + len > FILES_NAMES_CAP)
				out->dropped++;
			else
			{
				memcpy(out->bytes + used, entry->d_name, len);
				out->name[out->count] = out->bytes + used;
				out->count++;
				used += len;
			}
		}
		entry = readdir(handle);
	}
	closedir(handle);
	return (true);
}

void	files_list_free(t_files_list *list)
{
	free(list->name);
	free(list->bytes);
	list->name = NULL;
	list->bytes = NULL;
	list->count = 0;
}

/* a reader sees the old file or the new one, never half of either */
bool	files_write(const char *path, const char *data, size_t n)
{
	char	temp[PATH_MAX];
	int		fd;
	ssize_t	wrote;
	int		length;

	length = snprintf(temp, sizeof(temp), "%s.%d.tmp", path, (int)getpid());
	if (length < 0 || (size_t)length >= sizeof(temp))
		return (false);
	fd = open(temp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if (fd < 0)
		return (false);
	wrote = 0;
	while (n > 0 && wrote >= 0)
	{
		wrote = write(fd, data, n);
		if (wrote > 0)
		{
			data += wrote;
			n -= (size_t)wrote;
		}
	}
	if (close(fd) != 0 || n > 0 || rename(temp, path) != 0)
	{
		unlink(temp);
		return (false);
	}
	return (true);
}

bool	files_read(const char *path, char *out, size_t cap)
{
	int		fd;
	ssize_t	got;

	out[0] = '\0';
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return (false);
	got = read(fd, out, cap - 1);
	close(fd);
	if (got < 0)
		return (false);
	out[got] = '\0';
	return (true);
}

bool	files_is_dir(const char *path)
{
	struct stat	info;

	return (stat(path, &info) == 0 && S_ISDIR(info.st_mode));
}

bool	files_resolve(const char *path, char *out, size_t cap)
{
	char	real[PATH_MAX];

	if (realpath(path, real) == NULL || strlen(real) >= cap)
		return (false);
	strcpy(out, real);
	return (true);
}
