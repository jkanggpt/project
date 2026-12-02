/* 8방향 이웃을 네 모서리의 곡선 조각으로 분해합니다. 이웃하는 물 칸은 같은 꼭짓점 값을 씁니다. */
#ifndef CASTLE_SHORELINE_H
#define CASTLE_SHORELINE_H
#include <math.h> /* math.h의 선언을 이용함 */
static inline int game_shore_corner_mask(int mask, int corner) { /* 물가 corner 마스크 관련 처리를 수행함 */
    static const int bits[4][3]={{3,0,7},{1,0,4},{1,2,5},{3,2,6}};
    int code=0; /* 코드(code): 초기값으로 0 이용 */
    for(int k=0;k<3;k++) if(mask&(1<<bits[corner][k])) code|=1<<k;
    return code; /* 코드(code) 반환 */
}
static inline int game_shore_shape(int mask, int corner) { /* 물가 shape 관련 처리를 수행함 */
    int code=game_shore_corner_mask(mask,corner); /* 코드(code): 초기값으로 game_shore_corner_mask 반환값 이용 */
    return code?16+corner*8+code:-1;
}
static inline int game_shore_mask(int shape) { /* 물가 마스크 관련 처리를 수행함 */
    /* 각 조각의 사용 사분면을 보존하면서 전체48셀에도 서로 다른 해안 윤곽을 둡니다. */
    static const unsigned char masks[48]={145,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,86,90,83,75,212,156,225,141,204,78,77,139,216,154,89,27,201,195,29,135,232,51,45,39,147,153,166,30,209,202,102,108};
    return shape>=0&&shape<48?masks[shape]:0; /* shape>=0&&shape<48?masks[shape]:0 반환 */
}
static inline float game_shore_field(int mask, float x, float y) { /* 물가 직종 관련 처리를 수행함 */
    int right=x>=16, bottom=y>=16,corner=bottom?(right?2:3):(right?1:0); /* 오른쪽(right): 초기값으로 x>=16, bottom=y>=16,corner=bottom?(right?2:3):(right?1:0) 이용 */
    int code=game_shore_corner_mask(mask,corner);
    float u=fabsf(x-16)/32.0f,v=fabsf(y-16)/32.0f;
    return ((code&1)?u*(1-v):0)+((code&2)?v*(1-u):0)+((code&4)?u*v:0); /* ((code&1)?u*(1-v):0)+((code&2)?v*(1-u):0)+((code&4)?u*v:0) 반환 */
}
static inline int game_shore_index(int cold,int material,int shape,int variant) { /* 물가 인덱스 관련 처리를 수행함 */
    return (((cold*10+material)*48+shape)*4+variant); /* (((cold*10+material)*48+shape)*4+variant) 반환 */
}
#endif
