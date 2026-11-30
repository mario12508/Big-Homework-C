#ifndef IO_H
#define IO_H

#include "common.h"

/* Настраивает кодировку Windows и определяет поддержку очистки экрана. */
void io_init(void);

/* Очищает видимую область терминала и ставит курсор в начало. */
void io_clear_screen(void);
void io_print_separator(void);

/* Читает целую строку и преобразует её в int. При ошибке *out не меняется. */
Status io_read_int(const char *prompt, int *out);

/* Повторяет запрос при ошибке пользователя; EOF и ошибку потока возвращает. */
Status io_read_int_range(const char *prompt, int *out, int lo, int hi);

/* Ожидает строку до Enter; EOF и ошибка потока передаются вызывающему коду. */
Status io_wait_enter(void);

#endif
