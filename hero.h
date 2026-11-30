#ifndef HERO_H
#define HERO_H

#include "common.h"

/* Инициализирует нового героя с пустым инвентарём. */
void hero_init(Hero *hero);
void hero_print(const Hero *hero);
int hero_inventory_weight(const Hero *hero);

/* Показывает инвентарь. В *used записывает 1, если зелье выпито. */
Status hero_inventory_menu(Hero *hero, int *used);

/* Выдаёт опыт и запрашивает распределение очков; передаёт EOF/ошибку ввода. */
Status hero_add_exp(Hero *hero, int exp);

int hero_can_take_item(const Hero *hero, const Item *item);

/* При ошибке памяти или нехватке места герой не меняется. */
Status hero_take_item(Hero *hero, const Item *item);

int hero_has_item(const Hero *hero, ItemType type);

/* Возвращает 1, если израсходована одна кость удачи. */
int hero_use_reroll(Hero *hero);

/* При нулевом здоровье тратит один тотем и возвращает героя к жизни. */
int hero_revive(Hero *hero);

#endif
