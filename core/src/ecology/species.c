/* animal_classes — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

int expansion_is_phantom(int kind) { return kind >= 24 && kind <= 29; } /* expansion_is_phantom: kind >= 24 && kind <= 29 반환 */

CORE_API int32_t core_expansion_animal_class(int32_t kind) { /* 동물 class 관련 처리를 수행함 */
    if (kind < 0 || kind >= CORE_EXP_ANIMALS) /* kind < 0 || kind >= CORE_EXP_ANIMALS 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    return kind == 39 ? 3 : EXP_ANIMALS[kind].livestock ? 2 : expansion_is_phantom(kind) ? 1 : 0; /* kind == 39 ? 3 : EXP_ANIMALS[kind].livestock ? 2 : expansion_is_phantom(k… 반환 */
}
