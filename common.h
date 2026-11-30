#ifndef COMMON_H
#define COMMON_H

#include "list.h"

#define ITEM_NAME_MAX 64
#define GAME_MAX_FLOOR 10
#define GAME_ROOMS_PER_FLOOR 3
#define GAME_ROOM_COUNT (GAME_MAX_FLOOR * GAME_ROOMS_PER_FLOOR)

/* Ошибка ввода отличается от конца входного потока. */
typedef enum {
    STATUS_OK = 0,
    STATUS_EOF,
    STATUS_IO,
    STATUS_MEM,
    STATUS_FORMAT,
    STATUS_RANGE
} Status;

typedef enum {
    ITEM_HP = 0,
    ITEM_STR,
    ITEM_CAP,
    ITEM_REROLL,
    ITEM_POTION,
    ITEM_TOTEM
} ItemType;

typedef struct {
    char name[ITEM_NAME_MAX];
    ItemType type;
    int value;
    int weight;
} Item;

typedef struct {
    int level;
    int exp;
    int exp_next;
    int hp;
    int max_hp;
    int strength;
    int capacity;
    struct List inventory;
} Hero;

typedef struct {
    int level;
    int hp;
    int max_hp;
    int strength;
} Monster;

typedef struct {
    Hero hero;
    int floor;
    int room;               /* Номер следующей комнаты на этаже. */
    int game_over;
    int victory;
} Game;

#endif
