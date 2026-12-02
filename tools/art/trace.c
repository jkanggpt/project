/* trace.c — 동적 제작 경로를 실제 I/O 성공에 따라 원장에 기록합니다. */
#include "trace.h"
#include "storage.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
unsigned char *art_read_bytes(const char *path, int *size) {
    unsigned char *bytes = game_read_bytes(path, size);
    if (bytes) /* bytes 조건에 따라 분기함 */
        fprintf(stderr, "ARTINPUT\t%s\n", path);
    return bytes; /* 바이트수(bytes) 반환 */
}
int art_write_bytes(const char *path, const void *bytes, size_t size) { /* 바이트 처리를 기록함 */
    int ok = game_write_bytes(path, bytes, size); /* 성공여부(ok): 초기값으로 game_write_bytes 반환값 이용 */
    if (ok)
        fprintf(stderr, "ARTOUTPUT\t%s\n", path);
    return ok; /* 성공여부(ok) 반환 */
}
