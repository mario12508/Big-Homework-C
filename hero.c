#include <stdio.h>
#include "hero.h"
#include "io.h"
#include "list.h"
#include "item.h"

void hero_init(Hero *hero)
{
    hero->level = 1;
    hero->exp = 0;
    hero->exp_next = 50;
    hero->hp = 50;
    hero->max_hp = 50;
    hero->strength = 5;
    hero->capacity = 20;
    list_init(&hero->inventory, sizeof(Item));
}

void hero_print(const Hero *hero)
{
    printf("Уровень: %d (опыт %d/%d)\n",
           hero->level, hero->exp, hero->exp_next);
    printf("Здоровье: %d/%d | Сила атаки: %d\n",
           hero->hp, hero->max_hp, hero->strength);
    printf("Вес инвентаря: %d из %d\n",
           hero_inventory_weight(hero), hero->capacity);
}

int hero_inventory_weight(const Hero *hero)
{
    const struct ListNode *node;
    const Item *item;
    int weight;

    weight = 0;
    for (node = hero->inventory.head; node != NULL; node = node->next) {
        item = node->data;
        weight += item->weight;
    }
    return weight;
}

int hero_can_take_item(const Hero *hero, const Item *item)
{
    return item->weight <= hero->capacity - hero_inventory_weight(hero);
}

Status hero_take_item(Hero *hero, const Item *item)
{
    if (!item_valid(item))
        return STATUS_FORMAT;
    if (!hero_can_take_item(hero, item))
        return STATUS_RANGE;
    if (!list_push(&hero->inventory, item))
        return STATUS_MEM;
    item_apply(hero, item);
    return STATUS_OK;
}

/* level_up_menu: распределить три очка; неверный ввод очки не расходует. */
static Status level_up_menu(Hero *hero)
{
    int points, choice;
    Status status;

    for (points = 3; points > 0; points--) {
        printf("\nОсталось очков: %d\n", points);
        puts("1) Увеличить запас здоровья на 10");
        puts("2) Увеличить силу атаки на 1");
        puts("3) Нести на 5 единиц веса больше");
        status = io_read_int_range("Выбор: ", &choice, 1, 3);
        if (status != STATUS_OK)
            return status;
        switch (choice) {
        case 1:
            hero->max_hp += 10;
            hero->hp += 10;
            break;
        case 2:
            hero->strength++;
            break;
        case 3:
            hero->capacity += 5;
            break;
        }
    }
    return STATUS_OK;
}

Status hero_add_exp(Hero *hero, int exp)
{
    Status status;

    hero->exp += exp;
    while (hero->exp >= hero->exp_next) {
        hero->exp -= hero->exp_next;
        hero->level++;
        hero->exp_next += hero->exp_next / 2;
        printf("\nНовый уровень: %d\n", hero->level);
        status = level_up_menu(hero);
        if (status != STATUS_OK)
            return status;
    }
    return STATUS_OK;
}

static int use_potion(Hero *hero, int index)
{
    const Item *item;
    int heal;

    item = list_get(&hero->inventory, index);
    if (item->type != ITEM_POTION) {
        puts("Этот предмет нельзя выпить. Выберите зелье по его номеру в списке.");
        return 0;
    }
    if (hero->hp == hero->max_hp) {
        puts("Здоровье уже полное. Зелье осталось в инвентаре.");
        return 0;
    }
    heal = hero->max_hp - hero->hp;
    if (heal > item->value)
        heal = item->value;
    hero->hp += heal;
    printf("Вы выпили зелье. Здоровье: %d/%d.\n", hero->hp, hero->max_hp);
    list_remove(&hero->inventory, index);
    return 1;
}

static int find_item(const Hero *hero, ItemType type)
{
    const struct ListNode *node;
    const Item *item;
    int i;

    i = 0;
    for (node = hero->inventory.head; node != NULL; node = node->next, i++) {
        item = node->data;
        if (item->type == type)
            break;
    }
    return i;
}

int hero_has_item(const Hero *hero, ItemType type)
{
    return find_item(hero, type) < hero->inventory.count;
}

int hero_use_reroll(Hero *hero)
{
    return list_remove(&hero->inventory, find_item(hero, ITEM_REROLL));
}

int hero_revive(Hero *hero)
{
    if (hero->hp != 0 ||
        !list_remove(&hero->inventory, find_item(hero, ITEM_TOTEM)))
        return 0;
    hero->hp = hero->max_hp / 2 + hero->max_hp % 2;
    return 1;
}

Status hero_inventory_menu(Hero *hero, int *used)
{
    const struct ListNode *node;
    int i;
    int number;
    Status status;

    *used = 0;
    io_clear_screen();
    io_print_separator();
    puts("ИНВЕНТАРЬ");
    io_print_separator();
    printf("Вес вещей: %d из %d.\n",
           hero_inventory_weight(hero), hero->capacity);
    if (hero->inventory.count == 0) {
        puts("Рюкзак пуст.");
        return io_wait_enter();
    }
    i = 0;
    for (node = hero->inventory.head; node != NULL; node = node->next, i++) {
        printf("%d) ", i + 1);
        item_print(node->data);
    }
    if (!hero_has_item(hero, ITEM_POTION)) {
        puts("\nЗелий лечения нет.");
        return io_wait_enter();
    }

    puts("\nЧтобы выпить зелье, введите номер рядом с ним в списке выше.");
    status = io_read_int_range("Номер предмета (0 — назад): ", &number, 0,
                               hero->inventory.count);
    if (status != STATUS_OK || number == 0)
        return status;
    *used = use_potion(hero, number - 1);
    return *used ? STATUS_OK : io_wait_enter();
}
