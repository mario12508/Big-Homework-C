#include <stdio.h>
#include "combat.h"
#include "hero.h"
#include "io.h"
#include "rng.h"

/* hero_attack: получить урон; одна кость позволяет один раз перебросить единицу. */
static Status hero_attack(Hero *hero, int *damage)
{
    int roll, choice;
    Status status;

    roll = rng_d6();
    printf("Ваш бросок: %d\n", roll);
    if (roll == 1 && hero_has_item(hero, ITEM_REROLL)) {
        status = io_read_int_range("Потратить кость удачи? (1 - да, 0 - нет): ",
                                   &choice, 0, 1);
        if (status != STATUS_OK)
            return status;
        if (choice == 1 && hero_use_reroll(hero)) {
            roll = rng_d6();
            printf("Кость израсходована. Новый бросок: %d\n", roll);
        }
    }
    *damage = roll * hero->strength;
    printf("Ваш урон: %d\n", *damage);
    return STATUS_OK;
}

static int monster_attack(const Monster *monster)
{
    int roll;

    roll = rng_d6();
    printf("Бросок монстра: %d, урон: %d\n", roll, roll * monster->strength);
    return roll * monster->strength;
}

Status combat_fight(Hero *hero, Monster *monster)
{
    int choice, used, damage;
    Status status;

    while (hero->hp > 0 && monster->hp > 0) {
        io_print_separator();
        puts("БОЙ");
        printf("Герой: здоровье %d/%d, сила атаки %d\n",
               hero->hp, hero->max_hp, hero->strength);
        printf("Монстр: здоровье %d/%d, сила атаки %d\n",
               monster->hp, monster->max_hp, monster->strength);
        puts("1) Атаковать");
        puts("2) Открыть инвентарь");
        status = io_read_int_range("Ваш выбор: ", &choice, 1, 2);
        if (status != STATUS_OK)
            return status;

        if (choice == 2) {
            status = hero_inventory_menu(hero, &used);
            if (status != STATUS_OK)
                return status;
            if (!used) {
                io_clear_screen();
                continue;
            }
        } else {
            status = hero_attack(hero, &damage);
            if (status != STATUS_OK)
                return status;
            monster->hp -= damage;
            if (monster->hp < 0)
                monster->hp = 0;
            printf("Здоровье монстра: %d/%d.\n", monster->hp, monster->max_hp);
        }

        if (monster->hp == 0) {
            puts("Монстр повержен!");
            break;
        }
        hero->hp -= monster_attack(monster);
        if (hero->hp < 0)
            hero->hp = 0;
        if (hero_revive(hero))
            puts("Тотем бессмертия вернул вас к жизни и рассыпался. Бой продолжается!");
        printf("Здоровье героя: %d/%d.\n", hero->hp, hero->max_hp);
        if (hero->hp == 0)
            break;
        status = io_wait_enter();
        if (status != STATUS_OK)
            return status;
        io_clear_screen();
    }
    return STATUS_OK;
}
