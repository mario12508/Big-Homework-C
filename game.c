#include <stdio.h>
#include "game.h"
#include "hero.h"
#include "monster.h"
#include "item.h"
#include "combat.h"
#include "save.h"
#include "io.h"
#include "rng.h"

void game_init(Game *game)
{
    hero_init(&game->hero);
    game->floor = 1;
    game->room = 1;
    game->game_over = 0;
    game->victory = 0;
}

void game_free(Game *game)
{
    list_free(&game->hero.inventory);
}

static void print_room_screen(const Game *game)
{
    io_clear_screen();
    io_print_separator();
    printf("ЭТАЖ %d / %d | КОМНАТА %d / %d\n",
           game->floor, GAME_MAX_FLOOR, game->room, GAME_ROOMS_PER_FLOOR);
    io_print_separator();
}

static Status offer_item(Game *game)
{
    Item item;
    int choice;
    Status status;

    puts("\nВы нашли предмет.");
    item = item_generate(game->floor);
    item_print(&item);
    if (!hero_can_take_item(&game->hero, &item)) {
        puts("В инвентаре не хватает места. Предмет оставлен.");
        return io_wait_enter();
    }
    status = io_read_int_range("Взять предмет? (1 - да, 0 - нет): ",
                               &choice, 0, 1);
    if (status != STATUS_OK)
        return status;
    if (choice == 1) {
        status = hero_take_item(&game->hero, &item);
        if (status != STATUS_OK)
            return status;
        puts("Предмет добавлен в инвентарь.");
    } else {
        puts("Предмет оставлен.");
    }
    return io_wait_enter();
}

/* handle_room: обычная комната случайна, последняя всегда содержит босса. */
static Status handle_room(Game *game)
{
    Monster monster;
    int roll, is_boss, exp;
    Status status;

    print_room_screen(game);
    is_boss = game->floor == GAME_MAX_FLOOR &&
              game->room == GAME_ROOMS_PER_FLOOR;
    roll = is_boss ? 40 : rng_range(1, 100);
    if (roll <= 20) {
        puts("Комната пуста.");
        return io_wait_enter();
    }
    if (roll > 60) {
        puts("Вы нашли сундук.");
        return offer_item(game);
    }

    puts(is_boss ? "В комнате босс!" : "В комнате монстр!");
    monster = monster_generate(game->floor, is_boss);
    monster_print(&monster);
    status = combat_fight(&game->hero, &monster);
    if (status != STATUS_OK)
        return status;
    if (game->hero.hp == 0) {
        game->game_over = 1;
        return STATUS_OK;
    }

    exp = 20 + game->floor * 10 + (is_boss ? 100 : 0);
    printf("Опыт за победу: +%d\n", exp);
    status = hero_add_exp(&game->hero, exp);
    if (status != STATUS_OK)
        return status;
    if (is_boss) {
        game->victory = 1;
        game->game_over = 1;
        return STATUS_OK;
    }
    if (rng_range(1, 100) <= 60)
        return offer_item(game);
    return io_wait_enter();
}

static Status player_action(Game *game)
{
    int choice, used;
    Status status;

    for (;;) {
        print_room_screen(game);
        hero_print(&game->hero);
        puts("\n1) Идти в следующую комнату");
        puts("2) Показать героя");
        puts("3) Открыть инвентарь");
        puts("4) Сохранить игру");
        puts("5) Выйти в главное меню");
        status = io_read_int_range("Ваш выбор: ", &choice, 1, 5);
        if (status != STATUS_OK)
            return status;
        switch (choice) {
        case 1:
            return STATUS_OK;
        case 2:
            io_clear_screen();
            io_print_separator();
            puts("ХАРАКТЕРИСТИКИ ГЕРОЯ");
            io_print_separator();
            hero_print(&game->hero);
            status = io_wait_enter();
            break;
        case 3:
            status = hero_inventory_menu(&game->hero, &used);
            if (status == STATUS_OK && used)
                status = io_wait_enter();
            break;
        case 4:
            status = save_save(game, SAVE_PATH);
            if (status == STATUS_OK)
                puts("Игра сохранена.");
            else
                puts("Сохранить игру не удалось. Прежнее сохранение не заменено.");
            status = io_wait_enter();
            break;
        case 5:
            game->game_over = 1;
            return STATUS_OK;
        }
        if (status != STATUS_OK)
            return status;
    }
}

Status game_run(Game *game)
{
    int old_hp;
    Status status;

    status = STATUS_OK;
    while (!game->game_over) {
        status = player_action(game);
        if (status != STATUS_OK || game->game_over)
            break;
        status = handle_room(game);
        if (status != STATUS_OK || game->game_over)
            break;

        game->room++;
        if (game->room > GAME_ROOMS_PER_FLOOR) {
            game->room = 1;
            game->floor++;
            old_hp = game->hero.hp;
            game->hero.hp += game->hero.max_hp / 4;
            if (game->hero.hp > game->hero.max_hp)
                game->hero.hp = game->hero.max_hp;
            print_room_screen(game);
            printf("Переход на этаж %d. Восстановлено очков здоровья: %d.\n",
                   game->floor, game->hero.hp - old_hp);
            status = io_wait_enter();
            if (status != STATUS_OK)
                break;
        }
    }
    if (status != STATUS_OK)
        return status;
    if (game->victory) {
        puts("\nПобеда! Босс повержен, подземелье пройдено.");
        return io_wait_enter();
    }
    if (game->hero.hp == 0) {
        puts("\nГерой погиб.");
        return io_wait_enter();
    }
    return STATUS_OK;
}
