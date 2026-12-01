/* 토벌 휘장은 저장 슬롯과 별도로 보존합니다. */
#ifndef CASTLE_DRAGON_PROFILE_H
#define CASTLE_DRAGON_PROFILE_H
#include "storage.h"
#include <stdint.h>
typedef struct GameDragonProfile {
    uint32_t mask;
    char castle[3][48];
    int32_t first_day[3], earned_utc[3];
} GameDragonProfile;
int game_dragon_profile_load(GameDragonProfile *out,const char *directory);
int game_dragon_profile_save(const GameDragonProfile *profile,const char *directory);
int game_dragon_profile_award(GameDragonProfile *profile,int difficulty,const char *castle,int day,int eligible);
#endif
