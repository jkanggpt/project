/* 새로 그린 2차원 물가 표면을 공유 꼭짓점 곡선에 맞춰 발행합니다. 수역 판정은 바꾸지 않습니다. */
#include "image_ops.h"
#include "pipeline.h"
#include "shoreline.h" /* shoreline.h의 선언을 이용함 */
int art_curved_shore(const char *input,const char *output) { /* curved 물가 관련 처리를 수행함 */
    Image pages[2]={GenImageColor(2016,2016,BLANK),GenImageColor(2016,468,BLANK)};
    int failed=0; /* failed: 초기값으로 0 이용 */
    for(int cold=0;cold<2;cold++) {
        Image source=art_read_png(input,cold?"curved_cold.png":"curved_warm.png");
        if(!source.data){failed=1;continue;} /* source의 데이터(data) 값이 비어 있는지 확인함 */
        for(int material=0;material<10;material++) for(int shape=0;shape<48;shape++) for(int variant=0;variant<4;variant++) {
            int index=game_shore_index(cold,material,shape,variant), page=index/3136,slot=index%3136;
            int px=slot%56*36+2,py=slot/56*36+2,mask=game_shore_mask(shape); /* px: 초기값으로 slot%56*36+2,py=slot/56*36+2,mask=game_shore_mask(shape) 이용 */
            for(int y=0;y<32;y++) for(int x=0;x<32;x++) {
                float field=game_shore_field(mask,x+.5f,y+.5f);
                /* 변형은 칸 내부에서만 적용해 공유 가장자리의 연결점을 고정합니다. */
                float wave=sinf((x+variant*5)*.35f)*sinf(y*.29f)*sinf(x*PI/31)*sinf(y*PI/31)*.018f;
                float amount=field+wave;
                if(amount<.18f)continue; /* amount<.18f이면 이번 항목을 건너뜀 */
                float v=fmodf((y+x*.19f)/32.0f+variant*.217f,1.0f);
                float curve=.59f+.09f*sinf(v*PI*2);
                float u=fminf(.91f,fmaxf(.06f,curve+(.31f-amount)*1.4f)); /* u: 초기값으로 .91f·fmaxf(.06f,curve+(.31f-amount)*1… 중 작은 값 이용 */
                int sx=(int)((material%5+u)*source.width/5),sy=(int)((material/5+v)*source.height/2);
                Color color=((Color*)source.data)[sy*source.width+sx];
                color.a=255; /* color의 a: 255 저장 */
                ((Color*)pages[page].data)[(py+y)*pages[page].width+px+x]=color;
            }
            /* 2px 여백을 가장자리 색으로 채워 확대·축소 시 옆 셀을 섞지 않습니다. */
            for(int y=-2;y<34;y++)for(int x=-2;x<34;x++) {
                if(x>=0&&x<32&&y>=0&&y<32)continue;
                int xx=x<0?0:x>31?31:x,yy=y<0?0:y>31?31:y; /* 비교가로좌표(xx): 초기값으로 x<0?0:x>31?31:x,yy=y<0?0:y>31?31:y 이용 */
                ((Color*)pages[page].data)[(py+y)*pages[page].width+px+x]=((Color*)pages[page].data)[(py+yy)*pages[page].width+px+xx]; /* ((Color*)pages[page].data)[(py+y)*pages[page].width+px+x]: ((Color*)pages[page].data)[(py+yy)*pages[page].width+px+xx] 저장 */
            }
        }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    for(int i=0;i<2;i++){char name[40];snprintf(name,sizeof(name),"curved_shores_%d.png",i);art_save_png(output,name,pages[i]);UnloadImage(pages[i]);}
    printf("CURVED SHORE: cells=3840 pages=2 bytes=20030976 failed=%d\n",failed); /* 콘솔에 서식 문자열을 출력함 */
    return failed;
}
