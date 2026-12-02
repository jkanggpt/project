#ifndef CASTLE_ART_TRACE_H
#define CASTLE_ART_TRACE_H
#include <stddef.h> /* stddef.h의 선언을 이용함 */
unsigned char *art_read_bytes(const char *path, int *size);
int art_write_bytes(const char *path, const void *bytes, size_t size); /* art_write_bytes 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
