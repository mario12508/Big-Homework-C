#include <stdio.h>
#include "monster.h"
#include "rng.h"

Monster monster_generate(int floor, int is_boss)
{
    Monster monster;

    monster.level = floor + (is_boss ? 2 : 0);
    monster.max_hp = 15 + floor * 6 + rng_range(0, 5);
    monster.strength = 3 + floor;
    if (is_boss) {
        monster.max_hp += 30;
        monster.strength += 3;
    }
    monster.hp = monster.max_hp;
    return monster;
}

void monster_print(const Monster *monster)
{
    printf("Монстр: уровень %d, здоровье %d/%d, сила атаки %d\n",
           monster->level, monster->hp, monster->max_hp, monster->strength);
}
