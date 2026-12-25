#ifndef STRIKE_GAME_SOUND_SCENE_H
#define STRIKE_GAME_SOUND_SCENE_H

#include "Game/game_loop.h"

/* Радиусы и позиции в метрах. Панорама 0 слева, 0.5 по центру, 1 справа. */
const strike_enemy *sl_follow_ally(const strike_match_runtime *r);
void sl_emit(strike_game_loop *game,strike_sound_id id,float gain,float pitch,float pan);
void sl_world_sound(strike_game_loop *game,strike_sound_id id,mv_vec3 pos,
                    float radius,float gain,float pitch);
void sl_shot_sound(strike_game_loop *game,const strike_weapon_def *gun,const mv_vec3 *pos);
void sl_sound_runtime(void *context,const strike_runtime_event *event);
void sl_player_steps(strike_game_loop *g,mv_vec3 before,mv_events events);
void sl_bot_steps(strike_game_loop *g,float dt);

#endif
