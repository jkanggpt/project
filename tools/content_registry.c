/* content_registry.c — 공개 API에서 현재 콘텐츠 원장을 직접 생성합니다. */
#include <castle_core.h>
#include <castle_expansion.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
static void quoted(const char *s) { /* quoted 함수의 처리 범위를 정의함 */
    putchar('"');
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s; /* c: 초기값으로 (unsigned char)*s 이용 */
        if (c == '"' || c == '\\')
            putchar('\\');
        if (c < 32) /* c < 32 조건에 따라 분기함 */
            printf("\\u%04x", c);
        else
            putchar(c); /* putchar 함수를 호출함 */
    }
    putchar('"'); /* putchar 함수를 호출함 */
}
static void array(const int32_t *v, int n) { /* array 함수의 처리 범위를 정의함 */
    putchar('['); /* putchar 함수를 호출함 */
    for (int i = 0; i < n; i++)
        printf("%s%d", i ? "," : "", v[i]);
    putchar(']'); /* putchar 함수를 호출함 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    CoreNewGameParams params = {0}; /* 새 게임 설정(params): 모든 필드를 0으로 초기화함 */
    CoreWorld *world = NULL;
    params.seed = argc > 1 ? atoi(argv[1]) : 42;
    params.ruleset = 1; /* params의 ruleset: 1 저장 */
    strcpy(params.castle_name, "Registry");
    if (core_create(&params, NULL, &world) != CORE_OK)
        return 1; /* 1 반환 */
    printf("{\n\"buildings\":[");
    for (int i = 0; i < CORE_BLD_COUNT; i++) {
        CoreExpansionBuildingInfo b; /* b 저장 공간을 선언함 */
        if (core_expansion_building_info(i, &b) != CORE_OK) {
            core_destroy(world);
            return 1; /* 1 반환 */
        }
        printf("%s{\"id\":%d,\"key\":", i ? "," : "", i);
        quoted(b.key); /* quoted 함수를 호출함 */
        printf(",\"name\":");
        quoted(b.name);
        printf(",\"width\":%d,\"height\":%d,\"rank\":%d,\"workers\":%d,\"category\":%d,\"cost\":", b.w, b.h, /* 콘솔에 서식 문자열을 출력함 */
               b.rank, b.workers, b.category);
        array(b.cost, CORE_RES_COUNT);
        printf("}"); /* 콘솔에 서식 문자열을 출력함 */
    }
    printf("],\n\"animals\":[");
    for (int i = 0; i < CORE_EXP_ANIMALS; i++) { /* int i = 0부터 i < CORE_EXP_ANIMALS 동안 반복함 */
        CoreAnimalInfo a;
        if (core_expansion_animal_info(i, &a) != CORE_OK) {
            core_destroy(world); /* 월드와 소유 메모리를 해제함 */
            return 1;
        }
        printf("%s{\"id\":%d,\"name\":", i ? "," : "", i); /* 콘솔에 서식 문자열을 출력함 */
        quoted(a.name);
        printf(",\"hp\":%d,\"attack\":%d,\"food\":%d,\"leather\":%d,\"biomass\":%d,\"speed\":%d,\"swim\":%d,"
               "\"livestock\":%d}", /* 순서에 맞춰 "\"livestock\":%d}" 초기 데이터를 배치함 */
               a.hp, a.attack, a.food, a.leather, a.biomass, a.speed_milli, a.swim_milli, a.livestock);
    }
    printf("],\n\"resources\":["); /* 콘솔에 서식 문자열을 출력함 */
    for (int i = 0; i < CORE_RES_COUNT; i++) {
        printf("%s{\"id\":%d,\"key\":", i ? "," : "", i);
        quoted(core_expansion_resource_key(i)); /* quoted 함수를 호출함 */
        printf("}");
    }
    printf("],\n\"research\":["); /* 콘솔에 서식 문자열을 출력함 */
    for (int i = 0; i < 128; i++) {
        CoreResearchView r;
        if (core_get_research(world, i, &r) != CORE_OK) /* core_get_research(world, i, &r) != CORE_OK 조건에 따라 분기함 */
            break;
        printf("%s{\"id\":%d,\"key\":", i ? "," : "", i);
        quoted(r.key); /* quoted 함수를 호출함 */
        printf(",\"rank\":%d,\"gold\":%d,\"mana\":%d,\"points\":%d}", r.required_rank, r.cost_gold,
               r.cost_mana, r.points); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    printf("],\n\"barter\":[");
    for (int i = 1; i <= core_expansion_barter_count(); i++) { /* int i = 1부터 i <= core_expansion_barter_count() 동안 반복함 */
        CoreBarterRecipe r;
        if (core_expansion_barter_recipe(i, &r) != CORE_OK) {
            core_destroy(world); /* 월드와 소유 메모리를 해제함 */
            return 1;
        }
        printf("%s{\"id\":%d,\"rank\":%d,\"pay\":%d,\"pay_count\":%d,\"get\":%d,\"get_count\":%d,\"max_" /* 콘솔에 서식 문자열을 출력함 */
               "uses\":%d,\"weight\":%d,\"benefit_bp\":%d}",
               i > 1 ? "," : "", r.id, r.rank, r.pay_resource, r.pay_count, r.get_resource, r.get_count,
               r.max_uses, r.weight, r.benefit_bp); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    CoreAnimalView *animals = malloc(sizeof(*animals) * CORE_EXP_MAX_ANIMALS);
    int count = 0, wild = 0; /* 개수(count): 초기값으로 0, wild = 0 이용 */
    if (!animals || core_expansion_copy_animals(world, animals, CORE_EXP_MAX_ANIMALS, &count) != CORE_OK) {
        free(animals);
        core_destroy(world); /* 월드와 소유 메모리를 해제함 */
        return 1;
    }
    for (int i = 0; i < count; i++) /* int i = 0부터 i < count 동안 반복함 */
        wild += animals[i].alive && !animals[i].owner;
    free(animals);
    printf("],\n\"initial_world\":{\"seed\":%d,\"wild\":%d}}\n", params.seed, wild); /* 콘솔에 서식 문자열을 출력함 */
    core_destroy(world);
    return 0; /* 0 반환 */
}
