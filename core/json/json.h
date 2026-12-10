/* core/json/json.h: values read out of one JSON message.
** core/json/CONTRACT.md */
#ifndef JSON_H
# define JSON_H

# include "core/types.h"

const char	*json_find(const char *object, const char *key);
const char	*json_next(const char *array, const char *item);
bool		json_get_text(const char *value, char *out, size_t cap);
bool		json_get_number(const char *value, double *out);
bool		json_is_true(const char *value);

#endif
