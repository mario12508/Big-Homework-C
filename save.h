#ifndef SAVE_H
#define SAVE_H

#include "common.h"

#define SAVE_PATH "save.bin"

/* Бинарный файл с XOR-кодированием. Сохраняется состояние между комнатами.
   Новые данные сначала пишутся во временный файл; старый заменяется при успехе. */
Status save_save(const Game *game, const char *path);

/* Читает версии 1 и 2. При ошибке инициализированная игра не меняется. */
Status save_load(Game *game, const char *path);

#endif
