#ifndef SL_TERRA_H
#define SL_TERRA_H
#include "Game/level.h"
#include "raylib.h"
/* Статические ресурсы принадлежат графическому потоку до выхода из карты. */
bool sl_terra_draw(const strike_level *level,bool lite);
void sl_terra_release(void);
#endif
