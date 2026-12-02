/*
 * commands.h — 대화형 메뉴
 *
 * 메뉴는 "명령 표"(이름 + 실행 함수 포인터)로 만들어집니다.
 * 표에 한 줄을 추가하면 메뉴 항목이 생기고, 고른 번호의 함수가 불립니다.
 */
#ifndef CASTLE_CLI_COMMANDS_H
#define CASTLE_CLI_COMMANDS_H

#include "castle_core.h" /* castle_core.h의 선언을 이용함 */
#include "session.h"

#define CLI_PATH_BYTES 260

typedef struct CliContext { /* CliContext 구조체의 멤버 구성을 정의함 */
    CoreWorld *world;     /* 지금 진행 중인 게임 (없으면 NULL) */
    const CoreDefs *defs; /* 정의 (data 폴더에서 읽은 것) */
    GameSession *session; /* 그래픽판과 같은 이동·전투 실행기 */
    int running;          /* 0 이 되면 메뉴를 끝냄 */
    char save_path[CLI_PATH_BYTES];
} CliContext;

/* 메뉴 명령 하나. run 은 성공하면 1, 입력이 끝났으면(EOF) 0 */
typedef int (*CliCommandFn)(CliContext *context);

typedef struct CliCommand {
    const char *label; /* 표시문구(label) 저장 공간을 선언함 */
    CliCommandFn run;
    int needs_world; /* 게임이 있어야 쓸 수 있는 명령이면 1 */
} CliCommand;

/* 메인 메뉴를 돌립니다 */
void cli_run_menu(CliContext *context); /* cli_run_menu 함수의 인자·반환형을 선언함 */
/* 파일에서 게임을 불러와 context 의 게임으로 삼습니다. 성공 1 */
int cli_load_game(CliContext *context, const char *path); /* cli_load_game 함수의 인자·반환형을 선언함 */
/* 쌓인 이벤트를 모두 출력합니다 (생산 이벤트는 개수만 모아서) */
void cli_print_events(CoreWorld *world); /* cli_print_events 함수의 인자·반환형을 선언함 */
/* 한 칸 글자 (지도 보기용) */
char cli_building_symbol(int32_t type); /* cli_building_symbol 함수의 인자·반환형을 선언함 */

#endif
