#include <stdio.h>
#include <string.h>
#include "item.h"
#include "rng.h"

#define TOTEM_WEIGHT 12

void item_print(const Item *item)
{
    printf("%s (вес %d). ", item->name, item->weight);
    switch (item->type) {
    case ITEM_HP:
        printf("Увеличивает запас здоровья на %d.\n", item->value);
        break;
    case ITEM_STR:
        printf("Увеличивает силу атаки на %d.\n", item->value);
        break;
    case ITEM_CAP:
        printf("Позволяет нести на %d единиц веса больше.\n", item->value);
        break;
    case ITEM_REROLL:
        puts("Позволяет один раз перебросить кубик, если выпала единица.");
        break;
    case ITEM_POTION:
        printf("Восстанавливает до %d очков здоровья.\n", item->value);
        break;
    case ITEM_TOTEM:
        puts("Возвращает к жизни с половиной здоровья. Срабатывает один раз.");
        break;
    }
}

/* item_name: выбрать имя для группы этажей 1-3, 4-6 или 7-10. */
static const char *item_name(ItemType type, int floor)
{
    static const char *names[][3] = {
        {"Кожаный доспех", "Кольчуга", "Латы рыцаря"},
        {"Ржавый меч", "Стальной топор", "Клинок тьмы"},
        {"Походный рюкзак", "Сумка алхимика", "Бездонный мешок"},
        {"Кость удачи", "Кость удачи", "Кость удачи"},
        {"Малое зелье лечения", "Эликсир бодрости", "Настойка знахаря"},
        {"Тотем бессмертия", "Тотем бессмертия", "Тотем бессмертия"}
    };
    int tier;

    tier = (floor - 1) / 3;
    if (tier > 2)
        tier = 2;
    return names[type][tier];
}

Item item_generate(int floor)
{
    Item item = {0};
    int roll, hi;

    roll = rng_range(1, 100);
    if (roll <= 30) {
        item.type = ITEM_POTION;
        item.value = 15 + rng_range(0, floor * 3);
    } else if (roll <= 50) {
        item.type = ITEM_HP;
        item.value = 5 + rng_range(0, floor * 2);
    } else if (roll <= 75) {
        item.type = ITEM_STR;
        hi = floor / 2;
        if (hi < 1)
            hi = 1;
        item.value = 1 + rng_range(0, hi);
    } else if (roll <= 93) {
        item.type = ITEM_CAP;
        item.value = 5 + rng_range(0, floor);
    } else if (roll <= 98) {
        item.type = ITEM_REROLL;
        item.value = 1;
    } else {
        item.type = ITEM_TOTEM;
        item.value = 1;
    }
    item.weight = item.type == ITEM_TOTEM ? TOTEM_WEIGHT
                                         : 1 + floor / 2 + rng_range(0, 2);
    snprintf(item.name, sizeof(item.name), "%s", item_name(item.type, floor));
    return item;
}

int item_valid(const Item *item)
{
    const unsigned char *p;
    int max_value;

    if (item->name[0] == '\0' ||
        memchr(item->name, '\0', sizeof(item->name)) == NULL)
        return 0;
    for (p = (const unsigned char *)item->name; *p != '\0'; p++)
        if (*p < 32 || *p == 127)
            return 0;

    if (item->type == ITEM_TOTEM)
        return item->weight == TOTEM_WEIGHT && item->value == 1;
    if (item->weight < 1 || item->weight > 3 + GAME_MAX_FLOOR / 2)
        return 0;

    switch (item->type) {
    case ITEM_HP: max_value = 5 + GAME_MAX_FLOOR * 2; break;
    case ITEM_STR: max_value = 1 + GAME_MAX_FLOOR / 2; break;
    case ITEM_CAP: max_value = 5 + GAME_MAX_FLOOR; break;
    case ITEM_REROLL: max_value = 1; break;
    case ITEM_POTION: max_value = 15 + GAME_MAX_FLOOR * 3; break;
    default: return 0;
    }
    return item->value >= 1 && item->value <= max_value;
}

void item_apply(Hero *hero, const Item *item)
{
    switch (item->type) {
    case ITEM_HP:
        hero->max_hp += item->value;
        hero->hp += item->value;
        break;
    case ITEM_STR:
        hero->strength += item->value;
        break;
    case ITEM_CAP:
        hero->capacity += item->value;
        break;
    case ITEM_REROLL:
    case ITEM_POTION:
    case ITEM_TOTEM:
        break;
    }
}
