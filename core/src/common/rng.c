/*
 * rng.c — PCG32 난수 생성기
 * 알고리즘: Melissa O'Neill, "PCG: A Family of Simple Fast Space-Efficient
 * Statistically Good Algorithms for Random Number Generation" (pcg-random.org, 최소 C 구현과 같은 방식)
 */
#include "rng.h"

void rng_seed(Rng *rng, uint64_t seed, uint64_t stream) { /* rng_seed: PCG 상태와 홀수 스트림을 초기화하고 시작 시드를 섞음 */
    rng->state = 0u; /* rng의 상태(state): 0 저장 */
    rng->inc = (stream << 1u) | 1u; /* inc 는 반드시 홀수여야 주기가 최대가 됩니다 */
    (void)rng_next(rng);
    rng->state += seed;
    (void)rng_next(rng); /* PCG 상태를 진행해 다음 32비트 난수를 반환함 */
}

uint32_t rng_next(Rng *rng) { /* rng_next: PCG 상태를 진행해 다음 32비트 난수를 반환함 */
    uint64_t old = rng->state; /* 이전값(old): 초기값으로 rng의 상태(state) 이용 */
    uint32_t xorshifted;
    uint32_t rot;

    rng->state = old * 6364136223846793005ULL + rng->inc; /* rng의 상태(state): old * 6364136223846793005ULL + rng->inc 저장 */
    xorshifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
    rot = (uint32_t)(old >> 59u);
    /* 32에서 빼는 대신 비트 마스크를 써서 rot == 0 일 때 32비트 시프트(정의되지 않은 동작)를 피합니다 */
    return (xorshifted >> rot) | (xorshifted << ((0u - rot) & 31u));
}

int32_t rng_range(Rng *rng, int32_t lo, int32_t hi) { /* rng_range: 나머지 편향을 제거한 양끝 포함 범위 난수를 구함 */
    uint32_t span;
    uint32_t limit;
    uint32_t r; /* r 저장 공간을 선언함 */

    if (lo >= hi) {
        return lo; /* lo 반환 */
    }
    span = (uint32_t)((int64_t)hi - (int64_t)lo + 1);
    /* 나머지 연산의 치우침을 없애기 위해, 나누어떨어지지 않는 위쪽 구간은 다시 뽑습니다 */
    limit = (uint32_t)(0u - span) % span;
    do {
        r = rng_next(rng); /* r: 다음 PCG32 난수 저장 */
    } while (r < limit);
    return (int32_t)((int64_t)lo + (int64_t)(r % span)); /* (int32_t)((int64_t)lo + (int64_t)(r % span)) 반환 */
}

int rng_chance_permille(Rng *rng, int32_t permille) { /* rng_chance_permille: 0~1000 천분율 확률로 성공 여부를 정함 */
    if (permille <= 0) { /* permille <= 0 조건에 따라 분기함 */
        return 0;
    }
    if (permille >= 1000) { /* permille >= 1000 조건에 따라 분기함 */
        return 1;
    }
    return rng_range(rng, 0, 999) < permille; /* rng_range(rng, 0, 999) < permille 반환 */
}
