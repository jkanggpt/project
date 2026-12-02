/* identity — 현재 기능의 단일 구현 */
#include "expansion.h"
#include "placement.h"
#include "rank.h" /* rank.h의 선언을 이용함 */
#include "villager_ai.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

void expansion_choose_identity(World *w, Villager *v) { /* 신원 처리를 선택함 */
    const char *entry = NULL, *name = NULL;
    int sex = 0; /* sex: 초기값으로 0 이용 */
    int start = rng_range(&w->rng, 0, w->defs.name_count - 1);
    for (int attempt = 0; attempt < w->defs.name_count; attempt++) {
        entry = w->defs.names[(start + attempt) % w->defs.name_count].text; /* entry: w->defs.names[(start + attempt) % w->defs.name_count].text 저장 */
        sex = entry[0] == 'F' && entry[1] == ':';
        name = ((entry[0] == 'M' || entry[0] == 'F') && entry[1] == ':') ? entry + 2 : entry;
        int in_use = 0; /* in_use: 초기값으로 0 이용 */
        for (int i = 0; i < w->villager_count; i++)
            in_use |= w->villagers[i] != v && strcmp(w->villagers[i]->name, name) == 0;
        if (!in_use) /* in_use 중 0 또는 널인 값이 있는지 확인함 */
            break;
    }
    if (!name) /* 이름(name) 중 0 또는 널인 값이 있는지 확인함 */
        name = u8"주민";
    strcpy(v->name, name);
    v->sex = sex; /* v의 sex: sex 저장 */
    v->appearance = rng_range(&w->rng, 0, 23) * 2 + sex;
    for (int attempt = 0; attempt < 4; attempt++) {
        int recent = 0, checked = 0; /* recent: 초기값으로 0, checked = 0 이용 */
        for (int i = w->villager_count - 1; i >= 0 && checked < 8; i--)
            if (w->villagers[i] != v && w->villagers[i]->sex == sex) {
                checked++; /* checked를 1 증가시킴 */
                recent |= w->villagers[i]->appearance == v->appearance;
            }
        if (!recent || rng_range(&w->rng, 0, 3) == 0) /* !recent || rng_range(&w->rng, 0, 3) == 0 조건에 따라 분기함 */
            break;
        v->appearance = rng_range(&w->rng, 0, 23) * 2 + sex; /* v의 appearance: rng_range(&w->rng, 0, 23) * 2 + sex 저장 */
    }
}
