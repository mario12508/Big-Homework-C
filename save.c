#include <stdio.h>
#include <string.h>
#include "save.h"
#include "game.h"
#include "hero.h"
#include "item.h"
#include "list.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define SAVE_KEY 0x5A
#define SAVE_VERSION 2
#define SAVE_VERSION_WITH_IDS 1
#define SAVE_PATH_MAX 512
#define SAVE_VALUE_LIMIT 10000

/* Начало заголовка одинаково в обеих версиях. */
typedef struct {
    char signature[4];
    int version;
    int floor;
    int room;
} SaveHeader;

typedef struct {
    int level;
    int exp;
    int exp_next;
    int hp;
    int max_hp;
    int strength;
    int capacity;
    int item_count;
} SaveHero;

/* xor_crypt: повторное применение восстанавливает исходные байты. */
static void xor_crypt(void *data, int size)
{
    unsigned char *bytes;
    int i;

    bytes = data;
    for (i = 0; i < size; i++)
        bytes[i] ^= SAVE_KEY;
}

static Status read_block(FILE *file, void *data, int size)
{
    if (fread(data, (unsigned int)size, 1, file) != 1)
        return ferror(file) ? STATUS_IO : STATUS_FORMAT;
    xor_crypt(data, size);
    return STATUS_OK;
}

static Status write_block(FILE *file, void *data, int size)
{
    xor_crypt(data, size);
    return fwrite(data, (unsigned int)size, 1, file) == 1 ? STATUS_OK : STATUS_IO;
}

/* game_valid: проверить границы и связи между полями сохранённой игры. */
static int game_valid(const Game *game, int legacy_next_id)
{
    const Hero *hero;
    const struct ListNode *node;
    const Item *item;
    int completed, max_exp, total_exp, threshold;
    int base_hp, base_strength, base_capacity, points, i;

    hero = &game->hero;
    if (game->floor < 1 || game->floor > GAME_MAX_FLOOR ||
        game->room < 1 || game->room > GAME_ROOMS_PER_FLOOR ||
        game->game_over != 0 || game->victory != 0)
        return 0;
    completed = (game->floor - 1) * GAME_ROOMS_PER_FLOOR + game->room - 1;
    if (hero->inventory.count > completed ||
        legacy_next_id > completed + 1 ||
        hero->level < 1 || hero->level > GAME_ROOM_COUNT + 1 ||
        hero->exp < 0 || hero->exp > SAVE_VALUE_LIMIT ||
        hero->exp_next < 1 || hero->exp_next > SAVE_VALUE_LIMIT ||
        hero->max_hp < 1 || hero->max_hp > SAVE_VALUE_LIMIT ||
        hero->hp < 1 || hero->hp > hero->max_hp ||
        hero->strength < 1 || hero->strength > SAVE_VALUE_LIMIT ||
        hero->capacity < 1 || hero->capacity > SAVE_VALUE_LIMIT)
        return 0;

    max_exp = 0;
    for (i = 0; i < completed; i++)
        max_exp += 20 + (i / GAME_ROOMS_PER_FLOOR + 1) * 10;
    total_exp = hero->exp;
    threshold = 50;
    for (i = 1; i < hero->level; i++) {
        total_exp += threshold;
        if (total_exp > max_exp)
            return 0;
        threshold += threshold / 2;
    }
    if (hero->exp_next != threshold || hero->exp >= threshold || total_exp > max_exp)
        return 0;

    base_hp = hero->max_hp;
    base_strength = hero->strength;
    base_capacity = hero->capacity;
    for (node = hero->inventory.head; node != NULL; node = node->next) {
        item = node->data;
        if (!item_valid(item))
            return 0;
        switch (item->type) {
        case ITEM_HP:  base_hp -= item->value; break;
        case ITEM_STR: base_strength -= item->value; break;
        case ITEM_CAP: base_capacity -= item->value; break;
        case ITEM_REROLL:
        case ITEM_POTION:
        case ITEM_TOTEM:
            break;
        }
    }
    if (hero_inventory_weight(hero) > hero->capacity ||
        base_hp < 50 || (base_hp - 50) % 10 != 0 ||
        base_strength < 5 ||
        base_capacity < 20 || (base_capacity - 20) % 5 != 0)
        return 0;
    points = (base_hp - 50) / 10 + base_strength - 5 + (base_capacity - 20) / 5;
    return points == 3 * (hero->level - 1);
}

/* replace_file: заменить старый файл только после успешной записи нового. */
static int replace_file(const char *temp_path, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temp_path, path, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(temp_path, path) == 0;
#endif
}

Status save_save(const Game *game, const char *path)
{
    SaveHeader header = {0};
    SaveHero stats = {0};
    const struct List *inventory;
    const struct ListNode *node;
    Item item;
    char temp_path[SAVE_PATH_MAX];
    FILE *file;
    Status status;
    int n;

    if (game == NULL || path == NULL || !game_valid(game, 0))
        return STATUS_FORMAT;
    n = snprintf(temp_path, sizeof(temp_path), "%s.tmp", path);
    if (n < 0 || n >= SAVE_PATH_MAX)
        return STATUS_RANGE;
    file = fopen(temp_path, "wb");
    if (file == NULL)
        return STATUS_IO;

    memcpy(header.signature, "BHW1", sizeof(header.signature));
    header.version = SAVE_VERSION;
    header.floor = game->floor;
    header.room = game->room;
    inventory = &game->hero.inventory;
    stats.level = game->hero.level;
    stats.exp = game->hero.exp;
    stats.exp_next = game->hero.exp_next;
    stats.hp = game->hero.hp;
    stats.max_hp = game->hero.max_hp;
    stats.strength = game->hero.strength;
    stats.capacity = game->hero.capacity;
    stats.item_count = inventory->count;

    status = write_block(file, &header, sizeof(header));
    if (status == STATUS_OK)
        status = write_block(file, &stats, sizeof(stats));
    for (node = inventory->head; status == STATUS_OK && node != NULL;
         node = node->next) {
        item = *(const Item *)node->data;
        status = write_block(file, &item, sizeof(item));
    }
    if (fclose(file) != 0)
        status = STATUS_IO;
    if (status == STATUS_OK && !replace_file(temp_path, path))
        status = STATUS_IO;
    if (status != STATUS_OK)
        remove(temp_path);
    return status;
}

/* В версии 1 перед каждым предметом записывался его внутренний номер. */
static Status read_inventory(FILE *file, struct List *inventory,
                             int count, int legacy_next_id)
{
    int used[GAME_ROOM_COUNT + 1] = {0};
    int i, id;
    Item item;
    Status status;

    for (i = 0; i < count; i++) {
        if (legacy_next_id != 0) {
            status = read_block(file, &id, sizeof(id));
            if (status != STATUS_OK)
                return status;
            if (id < 1 || id >= legacy_next_id || used[id])
                return STATUS_FORMAT;
            used[id] = 1;
        }
        status = read_block(file, &item, sizeof(item));
        if (status != STATUS_OK)
            return status;
        if (legacy_next_id != 0 && item.type == ITEM_TOTEM)
            return STATUS_FORMAT;
        if (!list_push(inventory, &item))
            return STATUS_MEM;
    }
    return STATUS_OK;
}

Status save_load(Game *game, const char *path)
{
    SaveHeader header;
    SaveHero stats;
    Game loaded;
    FILE *file;
    Status status;
    int legacy_next_id, extra;

    if (game == NULL || path == NULL)
        return STATUS_FORMAT;
    file = fopen(path, "rb");
    if (file == NULL)
        return STATUS_IO;
    legacy_next_id = 0;
    status = read_block(file, &header, sizeof(header));
    if (status == STATUS_OK &&
        (memcmp(header.signature, "BHW1", sizeof(header.signature)) != 0 ||
         (header.version != SAVE_VERSION && header.version != SAVE_VERSION_WITH_IDS)))
        status = STATUS_FORMAT;
    if (status == STATUS_OK && header.version == SAVE_VERSION_WITH_IDS) {
        status = read_block(file, &legacy_next_id, sizeof(legacy_next_id));
        if (status == STATUS_OK &&
            (legacy_next_id < 1 || legacy_next_id > GAME_ROOM_COUNT))
            status = STATUS_FORMAT;
    }
    if (status == STATUS_OK)
        status = read_block(file, &stats, sizeof(stats));
    if (status == STATUS_OK &&
        (stats.item_count < 0 || stats.item_count > GAME_ROOM_COUNT))
        status = STATUS_FORMAT;

    game_init(&loaded);
    if (status == STATUS_OK) {
        loaded.floor = header.floor;
        loaded.room = header.room;
        loaded.hero.level = stats.level;
        loaded.hero.exp = stats.exp;
        loaded.hero.exp_next = stats.exp_next;
        loaded.hero.hp = stats.hp;
        loaded.hero.max_hp = stats.max_hp;
        loaded.hero.strength = stats.strength;
        loaded.hero.capacity = stats.capacity;
        status = read_inventory(file, &loaded.hero.inventory,
                                stats.item_count, legacy_next_id);
    }
    if (status == STATUS_OK) {
        extra = fgetc(file);
        if (ferror(file))
            status = STATUS_IO;
        else if (extra != EOF || !game_valid(&loaded, legacy_next_id))
            status = STATUS_FORMAT;
    }
    if (fclose(file) != 0)
        status = STATUS_IO;
    if (status != STATUS_OK) {
        game_free(&loaded);
        return status;
    }

    game_free(game);
    *game = loaded;
    return STATUS_OK;
}
