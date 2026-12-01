/* 손으로 그린 재질을 육지 쪽 접합 셀로 패킹합니다. 수역 윤곽은 수정하지 않습니다. */
#include "image_ops.h"
#include "pipeline.h"
static Color sampled(Image im,int x,int y) {return ((Color *)im.data)[y*im.width+x];}
static Image material_cell(Image source,int row,int variant) {
    int x=variant*source.width/4,y=row*source.height/6;
    Image out=ImageFromImage(source,(Rectangle){(float)x,(float)y,(float)(source.width/4),(float)(source.height/6)});
    ImageResizeNN(&out,32,32);return out;
}
static void put_cell(Image *atlas,Image material,int index,int mask,int corner,int band,int mixed) {
    Color *pixels=atlas->data;float cap=band?.30f:.65f;
    for(int y=0;y<32;y++)for(int x=0;x<32;x++) {
        float distance=40;int dir=0;
        if(corner>=0) {
            int right=corner==1||corner==2,bottom=corner>=2;
            distance=2*hypotf((float)(right?31-x:x),(float)(bottom?31-y:y));
        } else for(int d=0;d<4;d++)if(mask&(1<<d)) {
            float n=(float)(d==0?y:d==1?31-x:d==2?31-y:x);
            if(n<distance){distance=n;dir=d;}
        }
        if(distance>=32 || (!mask && corner<0))continue;
        int tx=x,ty=y;
        if(dir==1){tx=y;ty=31-x;}else if(dir==2){tx=31-x;ty=31-y;}else if(dir==3){tx=31-y;ty=x;}
        Color c=sampled(material,tx,ty);
        float scatter=((int)c.r-(int)c.b)*.012f;
        float t=fmaxf(0,1-(distance+scatter)/32);t=t*t*(3-2*t);
        /* 첫 띠의 안쪽은 둘째 띠의 최대 농도와 이어집니다. */
        if(!band && corner<0 && !mixed)t=.46f+.54f*t;
        c.a=(unsigned char)fminf(cap*255,c.a*t*cap*(mixed?.62f:1));
        if(!c.a)c=BLANK;
        pixels[(size_t)(index/56*36+2+y)*atlas->width+index%56*36+2+x]=c;
    }
}
int art_land_blend(const char *input,const char *output) {
    Image sources[3],detail[3];int failed=0;
    for(int i=0;i<3;i++) {
        char file[80];snprintf(file,sizeof(file),"land_materials_%d.png",i);sources[i]=art_read_png(input,file);
        snprintf(file,sizeof(file),"biome_detail_%d.png",i);detail[i]=art_read_png(input,file);
        if(!sources[i].data || !detail[i].data)failed=1;
    }
    if(failed){for(int i=0;i<3;i++){UnloadImage(sources[i]);UnloadImage(detail[i]);}return 1;}
    Image atlas=GenImageColor(2016,1044,BLANK),gpu=GenImageColor(256,576,BLANK);
    for(int m=0;m<9;m++)for(int v=0;v<4;v++)for(int band=0;band<2;band++) {
        Image cell=material_cell(sources[m/3],(m%3)*2+band,v);
        for(int mask=0;mask<16;mask++)put_cell(&atlas,cell,(((m*16+mask)*4+v)*2+band),mask,-1,band,0);
        if(v<3)for(int c=0;c<4;c++)put_cell(&atlas,cell,1152+(((m*4+c)*3+v)*2+band),0,c,band,0);
        UnloadImage(cell);
    }
    static const int pair_material[4]={4,6,7,5};
    for(int p=0;p<4;p++)for(int v=0;v<4;v++) {
        int m=pair_material[p];Image cell=material_cell(sources[m/3],m%3*2,v);
        for(int mask=0;mask<16;mask++)put_cell(&atlas,cell,1368+(p*16+mask)*4+v,mask,-1,0,1);
        UnloadImage(cell);
    }
    for(int m=0;m<9;m++)for(int v=0;v<4;v++) {
        Image source=detail[m/3];
        Image cell=ImageFromImage(source,(Rectangle){v*(source.width/4.0f),(m%3)*(source.height/3.0f),source.width/4.0f,source.height/3.0f});
        ImageResizeNN(&cell,64,64);
        ImageDraw(&gpu,cell,(Rectangle){0,0,64,64},(Rectangle){v*64.0f,m*64.0f,64,64},WHITE);UnloadImage(cell);
    }
    art_save_png(output,"land_shore_blend_0.png",atlas);art_save_png(output,"biome_gpu_detail.png",gpu);
    UnloadImage(atlas);UnloadImage(gpu);for(int i=0;i<3;i++){UnloadImage(sources[i]);UnloadImage(detail[i]);}
    return 0;
}
