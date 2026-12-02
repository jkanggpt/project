/* 날짜·시각에서 해와 달의 방위·고도와 하늘빛을 계산합니다. 화면 표현 전용이며 게임 규칙과 무관합니다. */
#ifndef CASTLE_GAME_SKY_H
#define CASTLE_GAME_SKY_H

typedef struct GameSky { /* GameSky 구조체의 멤버 구성을 정의함 */
    /* 방위는 남쪽 0°, 서쪽 +90°(도). 고도는 지평선 0°. */
    float sun_azimuth, sun_elevation, moon_azimuth, moon_elevation;
    /* 달 위상 0 삭·0.5 보름, 밝은 면 비율 0~1. */
    float moon_phase, moon_illumination;
    /* 그림자·면 음영에 쓰는 주 방향광(해 또는 달): 빛 쪽을 향하는 세계 방향(x 동, y 남, z 위)과 고도. */
    float direction[3], elevation, color[3], intensity;
    int moon_primary;
    /* 주변광(0.065 밤 ~ 0.50 낮)과 등불을 켤 어둠 정도(0 낮 ~ 1 밤). 둘 다 해 고도에 따라 연속입니다. */
    float ambient, darkness;
} GameSky;

/* day_of_year: 봄 첫날 0부터 year_days-1까지, minute: 0~1440(소수 허용), absolute_day: 1일째 0부터. */
GameSky game_sky(int day_of_year, int year_days, int absolute_day, float minute); /* game_sky 함수의 인자·반환형을 선언함 */
float game_light_multiplier(float minute); /* game_light_multiplier 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
