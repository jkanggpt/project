/* jobs.h — 현재 능률 조회와 일터 연결 */
#ifndef CASTLE_JOBS_H
#define CASTLE_JOBS_H
#include "world.h" /* world.h의 선언을 이용함 */
int32_t jobs_work_percent(const World *world, const Villager *villager, int32_t building_type); /* jobs_work_percent 함수의 인자·반환형을 선언함 */
void jobs_auto_assign(World *world); /* jobs_auto_assign 함수의 인자·반환형을 선언함 */
void jobs_assign_housing(World *world); /* jobs_assign_housing 함수의 인자·반환형을 선언함 */
void jobs_on_buildings_changed(World *world); /* jobs_on_buildings_changed 함수의 인자·반환형을 선언함 */
int jobs_assign_manual(World *world, Villager *villager, Building *building); /* jobs_assign_manual 함수의 인자·반환형을 선언함 */
void jobs_unassign_manual(World *world, Villager *villager); /* jobs_unassign_manual 함수의 인자·반환형을 선언함 */
void jobs_release_manual(World *world, Villager *villager); /* jobs_release_manual 함수의 인자·반환형을 선언함 */
#endif
