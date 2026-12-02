/* 같은 건물의 4방향 원화와 UI를 패킹합니다. 색상 키로 배경을 제거하지 않습니다. */
#include "image_ops.h"
#include "pipeline.h"
static Image fit_cell(Image src,int col,int row,int cols,int rows,int w,int h) { /* 맞춤 칸 관련 처리를 수행함 */
    Image cell=art_cut(src,col,row,cols,rows);ImageAlphaCrop(&cell,.05f);
    float scale=fminf((w-8.0f)/cell.width,(h-8.0f)/cell.height);
    int ww=(int)lroundf(cell.width*scale),hh=(int)lroundf(cell.height*scale); /* ww: 초기값으로 반올림한 정수 이용 */
    ImageResizeNN(&cell,ww,hh);Image out=GenImageColor(w,h,BLANK);
    ImageDraw(&out,cell,(Rectangle){0,0,(float)ww,(float)hh},(Rectangle){(w-ww)*.5f,h-hh-4.0f,(float)ww,(float)hh},WHITE);
    UnloadImage(cell);return out; /* CPU 이미지 메모리를 해제함 */
}
int art_production_update(const char *in,const char *out) { /* 생산 처리를 갱신함 */
    const char *keys[6]={"herb_garden","blast_furnace","breeding_center","ultradeep_mine","hunting_lodge","arcane_tower"}; /* *keys[6]: 배열·구조체 초기 항목을 지정함 */
    const int widths[6]={256,256,384,320,256,256};
    const int heights[6][4]={{256,256,256,256},{320,320,320,320},{320,320,320,320},{320,320,320,320},{322,348,311,344},{338,374,347,366}};
    int failed=0; /* failed: 초기값으로 0 이용 */
    for(int b=0;b<6;b++) {
        char file[128];snprintf(file,sizeof(file),"%s.png",keys[b]);Image src=art_read_png(in,file);if(!src.data){failed=1;continue;}
        for(int d=0;d<4;d++) {Image im=fit_cell(src,d%2,d/2,2,2,widths[b],heights[b][d]);snprintf(file,sizeof(file),"%s_%d.png",keys[b],d);art_save_png(out,file,im);UnloadImage(im);} /* int d=0부터 d<4 동안 반복함 */
        UnloadImage(src);
    }
    const char *ui[4]={"livestock_portraits","dragon_medals","icon_dragon_raid","event_forecast"}; /* 예보 아이콘 시트를 추가함 */ /* *ui[3]: 배열·구조체 초기 항목을 지정함 */
    const int cols[4]={7,3,1,4},rows[4]={2,1,1,2},sizes[4]={64,64,96,64}; /* 사건 순서대로 4×2셀 패킹 */
    for(int k=0;k<4;k++) {
        char file[128];snprintf(file,sizeof(file),"%s.png",ui[k]);Image src=art_read_png(in,file);if(!src.data){failed=1;continue;} /* char file[128];snprintf(file,sizeof(file),"%s.png",ui[k]);I…: art_read_png(in,file);if(!src.data){failed=1;continue;} 저장 */
        Image atlas=GenImageColor(cols[k]*sizes[k],rows[k]*sizes[k],BLANK);
        for(int r=0;r<rows[k];r++)for(int c=0;c<cols[k];c++) {Image cell=fit_cell(src,c,r,cols[k],rows[k],sizes[k],sizes[k]);ImageDraw(&atlas,cell,(Rectangle){0,0,(float)sizes[k],(float)sizes[k]},(Rectangle){c*(float)sizes[k],r*(float)sizes[k],(float)sizes[k],(float)sizes[k]},WHITE);UnloadImage(cell);}
        art_save_png(out,file,atlas);UnloadImage(src);UnloadImage(atlas); /* 이미지를 PNG로 저장함 */
    }
    Image src=art_read_png(in,"bridges.png"),atlas=GenImageColor(512,512,BLANK);
    if(!src.data)failed=1;else { /* src의 데이터(data) 값이 비어 있는지 확인함 */
        for(int d=0;d<4;d++) {
            Image deck=art_cut(src,d,0,4,2);ImageAlphaCrop(&deck,.1f);ImageCrop(&deck,(Rectangle){3,3,deck.width-6.0f,deck.height-6.0f});ImageResizeNN(&deck,128,128);
            for(int row=0;row<2;row++)ImageDraw(&atlas,deck,(Rectangle){0,0,128,128},(Rectangle){d*128.0f,row*128.0f,128,128},WHITE);UnloadImage(deck); /* int row=0부터 row<2 동안 반복함 */
            Image rail=art_cut(src,d,1,4,2);ImageAlphaCrop(&rail,.05f);int horizontal=(d%2)==0;ImageResizeNN(&rail,horizontal?128:32,horizontal?36:128);
            float xx=d==1?96.0f:0,yy=d==2?92.0f:0;
            ImageDraw(&atlas,rail,(Rectangle){0,0,(float)rail.width,(float)rail.height},(Rectangle){d*128.0f+xx,384+yy,(float)rail.width,(float)rail.height},WHITE);UnloadImage(rail); /* 원본 이미지 영역을 대상 이미지에 합성함 */
        }UnloadImage(src);art_save_png(out,"bridge_parts.png",atlas);
    }UnloadImage(atlas);return failed || art_errors; /* CPU 이미지 메모리를 해제함 */
}
