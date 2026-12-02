/* 사용자 폴더를 사용하지 않고 체크섬·중복 지급·백업 복구를 검사합니다. */
#include "dragon_profile.h"
#include "platform.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <string.h>
#define REQUIRE(v) do {if(!(v)){fprintf(stderr,"profile test line %d\n",__LINE__);return 1;}} while(0)
int main(void) { /* main 함수의 처리 범위를 정의함 */
    const char *dir="profile_fixture";GameDragonProfile a={0},b={0};
    REQUIRE(game_make_dirs(dir));
    const char *paths[]={"profile_fixture/dragon_medals.json","profile_fixture/dragon_medals.json.bak","profile_fixture/dragon_medals.json.tmp"}; /* *paths[]: 배열·구조체 초기 항목을 지정함 */
    for(int i=0;i<3;i++)(void)platform_remove_file(paths[i]);
    REQUIRE(!game_dragon_profile_load(&b,dir));REQUIRE(!b.mask);
    REQUIRE(!game_dragon_profile_award(&a,1,u8"시험 영지",229,0));REQUIRE(!a.mask); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(game_dragon_profile_award(&a,1,u8"노을 성채",229,1));REQUIRE(a.mask==2);
    REQUIRE(!game_dragon_profile_award(&a,1,u8"바뀐 이름",250,1));REQUIRE(!strcmp(a.castle[1],u8"노을 성채"));
    REQUIRE(game_dragon_profile_save(&a,dir));REQUIRE(game_dragon_profile_load(&b,dir));REQUIRE(!memcmp(&a,&b,sizeof(a))); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(game_dragon_profile_award(&a,2,u8"검은 성채",235,1));REQUIRE(game_dragon_profile_save(&a,dir));
    REQUIRE(game_write_bytes(paths[2],"incomplete",10));REQUIRE(game_dragon_profile_load(&b,dir));REQUIRE(b.mask==6);
    REQUIRE(game_write_bytes(paths[0],"damaged",7));REQUIRE(game_dragon_profile_load(&b,dir));REQUIRE(b.mask==2); /* 필수 검사 조건이 실패하면 현재 검사를 중단함 */
    REQUIRE(game_write_bytes(paths[1],"damaged",7));REQUIRE(!game_dragon_profile_load(&b,dir));REQUIRE(!b.mask);
    REQUIRE(!game_dragon_profile_save(&a,paths[1]));REQUIRE(a.mask==6);
    for(int i=0;i<3;i++)(void)platform_remove_file(paths[i]); /* int i=0부터 i<3 동안 반복함 */
    return 0;
}
