/* core/text/text.h: text built into a caller's fixed buffer, measured in
** terminal columns. core/text/CONTRACT.md */
#ifndef TEXT_H
# define TEXT_H

# include "core/types.h"

t_text	text_init(char *buf, size_t cap);
void	text_put(t_text *t, const char *s);
void	text_putn(t_text *t, const char *s, size_t n);
void	text_putf(t_text *t, const char *fmt, ...)
		__attribute__((format(printf, 2, 3)));
void	text_put_cp(t_text *t, uint32_t cp);
void	text_put_repeat(t_text *t, const char *unit, int32_t count);
void	text_put_json(t_text *t, const char *s);
int32_t	text_put_clip(t_text *t, const char *s, int32_t cols);
int32_t	text_width(const char *s);

#endif
