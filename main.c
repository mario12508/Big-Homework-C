#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "io.h"
#include "rng.h"
#include "save.h"

static void print_menu(void)
{
    io_clear_screen();
    io_print_separator();
    puts("ПОДЗЕМЕЛЬЯ");
    io_print_separator();
    puts("1) Новая игра");
    puts("2) Загрузить сохранение");
    puts("0) Выход");
}

int main(void)
{
    Game game;
    int choice;
    Status status, load_status;

    io_init();
    rng_init((unsigned int)time(NULL));
    for (;;) {
        print_menu();
        status = io_read_int_range("Ваш выбор: ", &choice, 0, 2);
        if (status == STATUS_EOF)
            break;
        if (status != STATUS_OK) {
            fputs("Не удалось прочитать ваш ответ.\n", stderr);
            return EXIT_FAILURE;
        }
        if (choice == 0)
            break;

        game_init(&game);
        if (choice == 2) {
            load_status = save_load(&game, SAVE_PATH);
            if (load_status == STATUS_OK)
                puts("Сохранение загружено.");
            else if (load_status == STATUS_MEM)
                puts("Для загрузки не хватило памяти.");
            else
                puts("Не удалось загрузить сохранение. Возможно, файл отсутствует или повреждён.");
            status = io_wait_enter();
            if (status == STATUS_OK && load_status != STATUS_OK) {
                game_free(&game);
                continue;
            }
        }

        if (status == STATUS_OK)
            status = game_run(&game);
        game_free(&game);
        if (status == STATUS_MEM) {
            puts("Не хватило памяти, чтобы продолжить игру.");
            status = io_wait_enter();
        }
        if (status == STATUS_EOF)
            break;
        if (status != STATUS_OK) {
            fputs("Из-за ошибки игру пришлось завершить.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    puts("\nДо свидания.");
    return EXIT_SUCCESS;
}
