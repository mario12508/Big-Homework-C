#ifndef GAME_H
#define GAME_H

#include "common.h"

/* Вызывается для новой игры; прежний инвентарь нужно сначала освободить. */
void game_init(Game *game);
void game_free(Game *game);

/* Запускает сессию; EOF и ошибки передаёт в main. */
Status game_run(Game *game);

#endif
