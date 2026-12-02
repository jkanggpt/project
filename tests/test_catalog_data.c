#include "fixtures/content.h"

int test_content_parameter(const char *name) { /* test_content_parameter의 회귀 검증 절차를 정의함 */
    int id = -1; /* 식별자(id): 초기값으로 -1 이용 */
    if (sscanf(name, "content_recipe_%d", &id) == 1 && id >= 1 && id <= 85) {
        fx_content_recipe124(id);
        return 1; /* 1 반환 */
    }
    if (sscanf(name, "content_animal_%d", &id) == 1 && id >= 0 && id < CORE_EXP_ANIMALS) {
        fx_content_animal124(id); /* fx_content_animal124 함수를 호출함 */
        return 1;
    }
    return 0; /* 0 반환 */
}
