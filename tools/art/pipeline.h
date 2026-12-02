#ifndef CASTLE_ART_PIPELINE_H
#define CASTLE_ART_PIPELINE_H
#include "storage.h" /* storage.h의 선언을 이용함 */
#include "trace.h"
#define game_read_bytes art_read_bytes
#define game_write_bytes art_write_bytes /* 게임 쓰기 바이트(game_write_bytes) 상수를 art_write_bytes로 정의함 */
const char *art_input(const char *relative); /* art_input 함수의 인자·반환형을 선언함 */
const char *art_stage_output(void); /* art_stage_output 함수의 인자·반환형을 선언함 */
const char *art_painted_output(void); /* art_painted_output 함수의 인자·반환형을 선언함 */
const char *art_stage_file(const char *relative); /* art_stage_file 함수의 인자·반환형을 선언함 */
int art_stage_base(int argc, char **argv); /* art_stage_base 함수의 인자·반환형을 선언함 */
int art_stage_buildings(int argc, char **argv); /* art_stage_buildings 함수의 인자·반환형을 선언함 */
int art_stage_nature(int argc, char **argv); /* art_stage_nature 함수의 인자·반환형을 선언함 */
int art_stage_scenery(int argc, char **argv); /* art_stage_scenery 함수의 인자·반환형을 선언함 */
int art_stage_residents(int argc, char **argv); /* art_stage_residents 함수의 인자·반환형을 선언함 */
int art_stage_interface(int argc, char **argv); /* art_stage_interface 함수의 인자·반환형을 선언함 */
int art_stage_services(int argc, char **argv); /* art_stage_services 함수의 인자·반환형을 선언함 */
int art_stage_production(int argc, char **argv); /* art_stage_production 함수의 인자·반환형을 선언함 */
int art_stage_wildlife(int argc, char **argv); /* art_stage_wildlife 함수의 인자·반환형을 선언함 */
int art_curved_shore(const char *in, const char *out); /* art_curved_shore 함수의 인자·반환형을 선언함 */
int art_production_update(const char *input,const char *output); /* art_production_update 함수의 인자·반환형을 선언함 */
int art_land_blend(const char *input,const char *output); /* art_land_blend 함수의 인자·반환형을 선언함 */
int art_settlement(const char *input, const char *output, int flags); /* art_settlement 함수의 인자·반환형을 선언함 */
int art_boss(const char *in, const char *out); /* art_boss 함수의 인자·반환형을 선언함 */
int art_work_effects(const char *in, const char *out); /* art_work_effects 함수의 인자·반환형을 선언함 */
#endif
