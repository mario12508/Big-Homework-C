#ifndef ITEM_H
#define ITEM_H

#include "common.h"

void item_print(const Item *item);

/* floor: 1..GAME_MAX_FLOOR. */
Item item_generate(int floor);

/* Проверяет поля предмета, прочитанного из сохранения. */
int item_valid(const Item *item);

/* Прибавляет постоянный бонус экипировки; расходники не применяет. */
void item_apply(Hero *hero, const Item *item);

#endif
