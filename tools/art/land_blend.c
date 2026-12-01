/* 손으로 그린 재질을 육지 쪽 접합 셀로 패킹합니다. 수역 윤곽은 수정하지 않습니다. */
#include "image_ops.h"
#include "pipeline.h"
static Color sampled(Image im,int x,int y) {return ((Color *)im.data)[y*im.width+x];}
static float linear(float c){c/=255;return c<=.04045f?c/12.92f:powf((c+.055f)/1.055f,2.4f);}
static float srgb(float c){c=fmaxf(0,fminf(1,c));return 255*(c<=.0031308f?c*12.92f:1.055f*powf(c,1/2.4f)-.055f);}
/* 표준 source-over로 그려도 선형 RGB 혼합이 되도록 상대 지면색에 대한 표시색을 굽습니다. */
static Color linear_overlay(Color c,Color land,float amount) {
    float a[3]={linear(land.r),linear(land.g),linear(land.b)},b[3]={linear(c.r),linear(c.g),linear(c.b)};
    float la=.2126f*a[0]+.7152f*a[1]+.0722f*a[2],lb=.2126f*b[0]+.7152f*b[1]+.0722f*b[2];
    float gain=lb>.0001f?fmaxf(.93f,fminf(1.07f,(la+lb)*.5f/lb)):1;
    if(fabsf(la-lb)<=fmaxf(la,lb)*.1f)gain=1;
    float hi=fmaxf(b[0],fmaxf(b[1],b[2])),lo=fminf(b[0],fminf(b[1],b[2]));
    float lh=fmaxf(a[0],fmaxf(a[1],a[2])),ll=fminf(a[0],fminf(a[1],a[2]));
    float sat=hi>.0001f?(hi-lo)/hi:0,land_sat=lh>.0001f?(lh-ll)/lh:0;
    float chroma=sat>.0001f?fminf(1,(land_sat+.15f)/sat):1;
    unsigned char *channels=&c.r;const unsigned char *base=&land.r;
    for(int i=0;i<3;i++) {
        float target=(lb+(b[i]-lb)*chroma)*gain;
        float mixed=srgb(a[i]*(1-amount)+target*amount);
        float encoded=amount>.00001f?(mixed-base[i]*(1-amount))/amount:base[i];
        channels[i]=(unsigned char)lroundf(fmaxf(0,fminf(255,encoded)));
    }
    c.a=(unsigned char)lroundf(amount*255);return c.a?c:BLANK;
}
static Image material_cell(Image source,int row,int variant) {
    int x=variant*source.width/4,y=row*source.height/6;
    Image out=ImageFromImage(source,(Rectangle){(float)x,(float)y,(float)(source.width/4),(float)(source.height/6)});
    ImageResizeNN(&out,32,32);return out;
}
static void put_cell(Image *atlas,Image material,Image land,int index,int mask,int corner,int band,int mixed) {
    Color *pixels=atlas->data;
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
        float t=fmaxf(0,1-distance/32);t=t*t*(3-2*t);
        /* 두 띠의 공유 경계는 12%이며 양쪽 미분도 0입니다. 세 번째 띠는 그리지 않습니다. */
        float weight=band?.12f*t:corner<0 && !mixed?.12f+.36f*t:.48f*t;
        if(mixed)weight*=.62f;
        c=linear_overlay(c,sampled(land,x,y),weight*c.a/255);
        pixels[(size_t)(index/56*36+2+y)*atlas->width+index%56*36+2+x]=c;
    }
}
int art_land_blend(const char *input,const char *output) {
    Image bases=art_read_png(art_input("nature"),"biomes.png");
    if(!bases.data)return 1;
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
        int biome=m<7?m:m+1;
        Image land=art_cut(bases,biome%3,biome/3,3,4);ImageResizeNN(&land,32,32);
        if(v&1)ImageFlipHorizontal(&land);if(v&2)ImageFlipVertical(&land);
        for(int mask=0;mask<16;mask++)put_cell(&atlas,cell,land,(((m*16+mask)*4+v)*2+band),mask,-1,band,0);
        if(v<3)for(int c=0;c<4;c++)put_cell(&atlas,cell,land,1152+(((m*4+c)*3+v)*2+band),0,c,band,0);
        UnloadImage(cell);UnloadImage(land);
    }
    static const int pair_material[4]={4,6,7,5};
    for(int p=0;p<4;p++)for(int v=0;v<4;v++) {
        int m=pair_material[p];Image cell=material_cell(sources[m/3],m%3*2,v);
        int biome=m<7?m:m+1;Image land=art_cut(bases,biome%3,biome/3,3,4);ImageResizeNN(&land,32,32);
        if(v&1)ImageFlipHorizontal(&land);if(v&2)ImageFlipVertical(&land);
        for(int mask=0;mask<16;mask++)put_cell(&atlas,cell,land,1368+(p*16+mask)*4+v,mask,-1,0,1);
        UnloadImage(cell);UnloadImage(land);
    }
    for(int m=0;m<9;m++)for(int v=0;v<4;v++) {
        Image source=detail[m/3];
        Image cell=ImageFromImage(source,(Rectangle){v*(source.width/4.0f),(m%3)*(source.height/3.0f),source.width/4.0f,source.height/3.0f});
        ImageResizeNN(&cell,64,64);
        ImageDraw(&gpu,cell,(Rectangle){0,0,64,64},(Rectangle){v*64.0f,m*64.0f,64,64},WHITE);UnloadImage(cell);
    }
    art_save_png(output,"land_shore_blend_0.png",atlas);art_save_png(output,"biome_gpu_detail.png",gpu);
    UnloadImage(atlas);UnloadImage(gpu);UnloadImage(bases);for(int i=0;i<3;i++){UnloadImage(sources[i]);UnloadImage(detail[i]);}
    return 0;
}
