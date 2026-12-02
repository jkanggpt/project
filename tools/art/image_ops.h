#ifndef CASTLE_ART_IMAGE_OPS_H
#define CASTLE_ART_IMAGE_OPS_H
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include "storage.h"
#include <castle_expansion.h>
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
extern int art_errors;
Image art_read_png(const char *dir, const char *name); /* art_read_png: PNG 원본을 RGBA 이미지로 읽음 */
void art_save_png(const char *dir, const char *name, Image image); /* art_save_png: 이미지를 PNG로 저장함 */
void art_clean(Image *image); /* art_clean: 알파 경계를 정리해 배경 잔상을 제거함 */
int art_seam(Image image, int n, int count, int vertical, int start, int end); /* art_seam: 인접 셀의 투명 경계에서 절단 위치를 구함 */
Image art_cut(Image image, int col, int row, int columns, int rows); /* art_cut: 원본 시트에서 해당 행·열의 셀을 분리함 */
void art_paste(Image *target, Image frame, int col, int row, int size, float scale); /* art_paste 함수의 인자·반환형을 선언함 */
void art_sequence(Image *target, Image source, int row, int rows, int target_row, int target_col, int columns, /* art_sequence 함수의 처리 범위를 정의함 */
                  int offset);
void art_image_reset(void); /* art_image_reset 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
