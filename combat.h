#ifndef COMBAT_H
#define COMBAT_H

#include "common.h"

/* STATUS_OK: бой окончен, исход определяется по здоровью.
   EOF/ошибка потока: бой прерван, вызывающий код завершает сессию. */
Status combat_fight(Hero *hero, Monster *monster);

#endif
