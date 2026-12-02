/* 토벌 휘장은 저장 슬롯과 별도로 보존합니다. */
#ifndef CASTLE_DRAGON_PROFILE_H
#define CASTLE_DRAGON_PROFILE_H
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <stdint.h>
typedef struct GameDragonProfile {
    uint32_t mask; /* 마스크(mask) 저장 공간을 선언함 */
    char castle[3][48];
    int32_t first_day[3], earned_utc[3]; /* first_day[3]·earned_utc[3] 저장 공간을 선언함 */
} GameDragonProfile;
int game_dragon_profile_load(GameDragonProfile *out,const char *directory); /* game_dragon_profile_load 함수의 인자·반환형을 선언함 */
int game_dragon_profile_save(const GameDragonProfile *profile,const char *directory); /* game_dragon_profile_save 함수의 인자·반환형을 선언함 */
int game_dragon_profile_award(GameDragonProfile *profile,int difficulty,const char *castle,int day,int eligible); /* game_dragon_profile_award 함수의 인자·반환형을 선언함 */
#endif
