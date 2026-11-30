#ifndef MONSTER_H
#define MONSTER_H

#include "common.h"

/* floor: 1..GAME_MAX_FLOOR; ненулевой is_boss усиливает монстра. */
Monster monster_generate(int floor, int is_boss);
void monster_print(const Monster *monster);

#endif
