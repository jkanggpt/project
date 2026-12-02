/* 기존 픽셀 원화를 보존하는 조명 표본입니다. */
#ifndef CASTLE_LIGHTING_PIXELS_H
#define CASTLE_LIGHTING_PIXELS_H
#define PIXEL_LIGHT_CELL 320 /* 화소 광원 칸(PIXEL_LIGHT_CELL) 상수를 320로 정의함 */
#define PIXEL_LIGHT_WIDTH 960
#define PIXEL_LIGHT_HEIGHT 640
int art_pixel_reference(const char *root, const char *output); /* art_pixel_reference 함수의 인자·반환형을 선언함 */
int art_pixel_lighting(const char *source, const char *output); /* art_pixel_lighting 함수의 인자·반환형을 선언함 */
int art_pixel_scene(const char *root, const char *output); /* art_pixel_scene 함수의 인자·반환형을 선언함 */
int art_pixel_check(const char *root); /* art_pixel_check 함수의 인자·반환형을 선언함 */
#endif
