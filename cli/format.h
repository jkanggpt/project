/*
 * format.h — 콘솔·그래픽 화면의 공용 한국어 문구
 *
 * 숫자·상태 코드와 현재 월드의 조회값을 사용자 문장으로 만듭니다.
 */
#ifndef CASTLE_CLI_FORMAT_H
#define CASTLE_CLI_FORMAT_H

#include <stddef.h> /* stddef.h의 선언을 이용함 */
#include <stdint.h>

#include "castle_core.h"

const char *fmt_season_name(int32_t season); /* fmt_season_name 함수의 인자·반환형을 선언함 */
const char *fmt_difficulty_name(int32_t difficulty); /* fmt_difficulty_name 함수의 인자·반환형을 선언함 */
const char *fmt_resource_name(int32_t resource); /* fmt_resource_name: 자원 번호의 한글 표시 이름을 구함 */
const char *fmt_terrain_name(int32_t terrain); /* fmt_terrain_name 함수의 인자·반환형을 선언함 */
/* 오류 코드를 사용자에게 보여 줄 문장으로 */
const char *fmt_result_message(int32_t code); /* fmt_result_message 함수의 인자·반환형을 선언함 */
/* 이벤트 하나를 문장으로 */
void fmt_event(const CoreEventView *event, char *out, size_t size); /* fmt_event 함수의 인자·반환형을 선언함 */
/* 조사 고르기: word 의 마지막 글자에 받침이 있으면 with_final("이", "을"), 없으면 without_final("가", "를")
 */
const char *fmt_josa(const char *word, const char *with_final, const char *without_final); /* fmt_josa 함수의 인자·반환형을 선언함 */
const char *fmt_building_name(int32_t type); /* fmt_building_name 함수의 인자·반환형을 선언함 */
void fmt_building_description(const CoreWorld *world, int type, char *out, size_t size); /* fmt_building_description 함수의 인자·반환형을 선언함 */
const char *fmt_place_result(int32_t result); /* fmt_place_result 함수의 인자·반환형을 선언함 */
const char *fmt_villager_state(int32_t state); /* fmt_villager_state 함수의 인자·반환형을 선언함 */
const char *fmt_trait_name(const char *key); /* fmt_trait_name 함수의 인자·반환형을 선언함 */
const char *fmt_weather_name(int32_t weather); /* fmt_weather_name 함수의 인자·반환형을 선언함 */
const char *fmt_nature_name(int32_t event); /* fmt_nature_name 함수의 인자·반환형을 선언함 */
const char *fmt_deny_reason(int32_t reason); /* fmt_deny_reason 함수의 인자·반환형을 선언함 */
const char *fmt_ledger_name(int32_t category); /* fmt_ledger_name 함수의 인자·반환형을 선언함 */
const char *fmt_threat_name(int32_t type); /* fmt_threat_name 함수의 인자·반환형을 선언함 */
const char *fmt_rank_name(int32_t rank); /* fmt_rank_name 함수의 인자·반환형을 선언함 */
const char *fmt_branch_name(int32_t branch); /* fmt_branch_name 함수의 인자·반환형을 선언함 */
const char *fmt_research_state(int32_t state); /* fmt_research_state 함수의 인자·반환형을 선언함 */
/* 연구 키 → 한국어 이름 (모르는 키는 그대로) */
const char *fmt_research_name(const char *key); /* fmt_research_name 함수의 인자·반환형을 선언함 */
/* 연구 효과 설명 (예: "농장 생산 +25%") */
void fmt_effect(int32_t effect, int32_t value, char *out, size_t size); /* fmt_effect 함수의 인자·반환형을 선언함 */
const char *fmt_tutorial_name(int32_t step); /* fmt_tutorial_name 함수의 인자·반환형을 선언함 */
const char *fmt_lose_reason(int32_t reason); /* fmt_lose_reason 함수의 인자·반환형을 선언함 */
const char *fmt_direction_name(int32_t direction); /* fmt_direction_name 함수의 인자·반환형을 선언함 */

/* "1년 봄 3일 (3일째) 06:00" */
void fmt_date(const CoreSummaryView *summary, char *out, size_t size); /* fmt_date 함수의 인자·반환형을 선언함 */
/* 세이브 한 줄 요약 (성채 이름, 날짜, 등급, 주민, 난이도, 승패) */
void fmt_save_info(const CoreSaveInfoView *info, char *out, size_t size); /* fmt_save_info 함수의 인자·반환형을 선언함 */

#endif
