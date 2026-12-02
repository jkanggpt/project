/* 현실 시간을 정수 마이크로초로 적립합니다. 정지·배속 전환에도 잔여분을 보존합니다. */
#ifndef CASTLE_GAME_REALTIME_H
#define CASTLE_GAME_REALTIME_H
#include <stdint.h> /* stdint.h의 선언을 이용함 */
#include <math.h>
typedef struct GameRealClock {
    int64_t remainder; /* remainder 저장 공간을 선언함 */
    double fractional_microseconds;
} GameRealClock;
static inline float game_real_clock_minutes(GameRealClock *clock, double seconds, int speed, /* real 시계 게임분 관련 처리를 수행함 */
                                             int multiplier) {
    if (!isfinite(seconds) || seconds <= 0 || speed <= 0 || multiplier <= 0)
        return 0; /* 0 반환 */
    double precise = seconds * 1000000.0 + clock->fractional_microseconds;
    int64_t microseconds = (int64_t)precise;
    clock->fractional_microseconds = precise - (double)microseconds; /* clock의 fractional_microseconds: precise - (double)microseconds 저장 */
    /* 12게임분/초를 밀리게임분 단위로 바꾸고 나머지를 다음 프레임에 넘깁니다. */
    int64_t units = microseconds * 12 * speed * multiplier + clock->remainder;
    clock->remainder = units % 1000;
    return (float)(units / 1000) / 1000.0f; /* (float)(units / 1000) / 1000.0f 반환 */
}
#endif
