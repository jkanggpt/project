/* 8방향 이웃을 네 모서리의 곡선 조각으로 분해합니다. 이웃하는 물 칸은 같은 꼭짓점 값을 씁니다. */
#ifndef CASTLE_SHORELINE_H
#define CASTLE_SHORELINE_H
#include <math.h>
static inline int game_shore_corner_mask(int mask, int corner) {
    static const int bits[4][3]={{3,0,7},{1,0,4},{1,2,5},{3,2,6}};
    int code=0;
    for(int k=0;k<3;k++) if(mask&(1<<bits[corner][k])) code|=1<<k;
    return code;
}
static inline int game_shore_shape(int mask, int corner) {
    int code=game_shore_corner_mask(mask,corner);
    return code?16+corner*8+code:-1;
}
static inline int game_shore_mask(int shape) {
    if(shape<16) return shape;
    static const int bits[4][3]={{3,0,7},{1,0,4},{1,2,5},{3,2,6}};
    int corner=(shape-16)/8, code=(shape-16)%8,mask=0;
    for(int k=0;k<3;k++) if(code&(1<<k)) mask|=1<<bits[corner][k];
    return mask;
}
static inline float game_shore_field(int mask, float x, float y) {
    int right=x>=16, bottom=y>=16,corner=bottom?(right?2:3):(right?1:0);
    int code=game_shore_corner_mask(mask,corner);
    float u=fabsf(x-16)/32.0f,v=fabsf(y-16)/32.0f;
    return ((code&1)?u*(1-v):0)+((code&2)?v*(1-u):0)+((code&4)?u*v:0);
}
static inline int game_shore_index(int cold,int material,int shape,int variant) {
    return (((cold*10+material)*48+shape)*4+variant);
}
#endif
