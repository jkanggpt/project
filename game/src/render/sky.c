/* 위도 40°의 간단한 천문 모형입니다. 1년(48일)에 맞춰 적위가 바뀌어 여름 해는 높고 길게,
   겨울 해는 낮고 짧게 뜹니다. 달은 8일 주기로 날마다 늦게 뜨고 위상에 따라 밝기가 바뀝니다.
   해가 지는 동안 해의 세기는 0으로 줄고 그 뒤에 달빛이 0에서 올라오므로 주 방향광이 바뀌는 순간에
   밝기가 튀지 않습니다. */
#include "sky.h"
#include <math.h>

#define SKY_LATITUDE 40.0f /* SKY_LATITUDE 상수를 40.0f로 정의함 */
#define SKY_TILT 23.44f
#define SKY_LUNAR_DAYS 8.0f
#define SKY_PI 3.14159265f /* SKY_PI 상수를 3.14159265f로 정의함 */
#define SKY_RAD (SKY_PI / 180.0f)

static float smooth(float edge0, float edge1, float x) { /* smooth 함수의 처리 범위를 정의함 */
    float t = fminf(1, fmaxf(0, (x - edge0) / (edge1 - edge0))); /* t: 초기값으로 1·fmaxf(0, (x - edge0) / (edge1 - … 중 작은 값 이용 */
    return t * t * (3 - 2 * t);
}
/* hour: 시간각(도, 정오 0), declination: 적위(도) → 방위·고도(도). */
static void place(float hour, float declination, float *azimuth, float *elevation) { /* place 함수의 처리 범위를 정의함 */
    float phi = SKY_LATITUDE * SKY_RAD, delta = declination * SKY_RAD, h = hour * SKY_RAD;
    float sine = sinf(phi) * sinf(delta) + cosf(phi) * cosf(delta) * cosf(h); /* sine: 초기값으로 사인 값 이용 */
    *elevation = asinf(fminf(1, fmaxf(-1, sine))) / SKY_RAD;
    *azimuth = atan2f(sinf(h), cosf(h) * sinf(phi) - tanf(delta) * cosf(phi)) / SKY_RAD; /* azimuth: atan2f(sinf(h), cosf(h) * sinf(phi) - tanf(delta) * cosf(phi)) / SKY_RAD 저장 */
}
/* 그림자 캐시가 매 프레임 무효화되지 않도록 방향을 묶습니다. 고도는 각도가 아니라 그림자 길이(높이당
   0.05) 단위로 묶어 해가 낮을 때도 그림자 끝이 한 번에 크게 뛰지 않게 하고, 방위는 1° 단위입니다.
   지평선 가까이에서는 그림자가 화면 밖까지 늘어나 비용만 커지므로 그림자 방향 고도는 14° 아래로
   내리지 않습니다(그때 빛 세기는 이미 많이 줄어 있습니다). */
static void aim(float azimuth, float elevation, float out[3]) { /* aim 함수의 처리 범위를 정의함 */
    azimuth = roundf(azimuth) * SKY_RAD;
    float length = 1.0f / tanf(fminf(89.0f, fmaxf(elevation, 14.0f)) * SKY_RAD); /* 길이(length): 초기값으로 1.0f / tanf(fminf(89.0f, fmaxf(elevation, 14.0f)) * SKY_RAD) 이용 */
    elevation = atanf(1.0f / fmaxf(.05f, roundf(length / .05f) * .05f));
    out[0] = -sinf(azimuth) * cosf(elevation);
    out[1] = cosf(azimuth) * cosf(elevation); /* out[1]: 코사인 값 저장 */
    out[2] = sinf(elevation);
}
GameSky game_sky(int day_of_year, int year_days, int absolute_day, float minute) { /* game_sky 함수의 처리 범위를 정의함 */
    GameSky sky = {0};
    if (year_days < 1)
        year_days = 48; /* 연도 일수(year_days): 48 저장 */
    float day = (float)day_of_year + minute / 1440.0f;
    /* 봄 중간(6일째)이 춘분, 여름 중간이 하지입니다. */
    float season = 2.0f * SKY_PI * (day - year_days / 8.0f) / (float)year_days;
    float declination = SKY_TILT * sinf(season);
    float hour = minute / 1440.0f * 360.0f - 180.0f; /* hour: 초기값으로 minute / 1440.0f * 360.0f - 180.0f 이용 */
    place(hour, declination, &sky.sun_azimuth, &sky.sun_elevation);
    sky.moon_phase = fmodf(((float)absolute_day + minute / 1440.0f) / SKY_LUNAR_DAYS, 1.0f);
    sky.moon_illumination = (1.0f - cosf(2.0f * SKY_PI * sky.moon_phase)) * .5f; /* sky의 moon_illumination: (1.0f - cosf(2.0f * SKY_PI * sky.moon_phase)) * .5f 저장 */
    place(hour - sky.moon_phase * 360.0f, SKY_TILT * sinf(season + 2.0f * SKY_PI * sky.moon_phase),
          &sky.moon_azimuth, &sky.moon_elevation);
    float sun = smooth(-4.0f, 8.0f, sky.sun_elevation); /* sun: 초기값으로 smooth 반환값 이용 */
    float night = 1.0f - smooth(-10.0f, -2.0f, sky.sun_elevation);
    float moon = sky.moon_illumination * smooth(-2.0f, 10.0f, sky.moon_elevation) * night * .14f;
    if (sun >= moon) { /* sun >= moon 조건에 따라 분기함 */
        float high = smooth(4.0f, 30.0f, sky.sun_elevation);
        sky.color[0] = .95f + (.74f - .95f) * high;
        sky.color[1] = .55f + (.71f - .55f) * high; /* sky.color[1]: .55f + (.71f - .55f) * high 저장 */
        sky.color[2] = .32f + (.63f - .32f) * high;
        sky.intensity = sun;
        sky.elevation = sky.sun_elevation; /* sky의 elevation: sky의 sun_elevation 저장 */
        aim(sky.sun_azimuth, sky.sun_elevation, sky.direction);
    } else {
        sky.moon_primary = 1; /* sky의 moon_primary: 1 저장 */
        sky.color[0] = .55f;
        sky.color[1] = .63f;
        sky.color[2] = .88f; /* sky.color[2]: .88f 저장 */
        sky.intensity = moon;
        sky.elevation = sky.moon_elevation;
        aim(sky.moon_azimuth, sky.moon_elevation, sky.direction); /* aim 함수를 호출함 */
    }
    sky.ambient = .065f + (.50f - .065f) * smooth(-10.0f, 12.0f, sky.sun_elevation) +
                  .03f * sky.moon_illumination * smooth(-2.0f, 10.0f, sky.moon_elevation) * night; /* .03f * sky.moon_illumination * smooth(-2.0f, 10.0f, sky.moon_elevation) * night 지정 필드의 초기값을 구성함 */
    sky.darkness = 1.0f - smooth(-6.0f, 6.0f, sky.sun_elevation);
    return sky; /* sky 반환 */
}

/* 모든 표시 경로가 공유하는 기본 낮밤 곡선입니다. UI에는 곱하지 않습니다. */
float game_light_multiplier(float minute) { /* 광원 multiplier 관련 처리를 수행함 */
    static const int times[]={0,299,300,360,420,1020,1140,1260,1439,1440};
    static const float values[]={.42f,.42f,.42f,.72f,1,1,.68f,.42f,.42f,.42f}; /* values[]: 배열·구조체 초기 항목을 지정함 */
    minute=fmodf(fmaxf(0,minute),1440);
    for(int i=1;i<10;i++) if(minute<=times[i]) return values[i-1]+(values[i]-values[i-1])*(minute-times[i-1])/(times[i]-times[i-1]);
    return .42f; /* .42f 반환 */
}
