/* 소량씩 제작한 전신 동작 원화와 신규 건물을 런타임 규격으로 패킹합니다. */
#include "image_ops.h"
#include "pipeline.h"
static const char *const turns[4]={"front","right","back","left"};
static const char *const skins[3]={"red","ancient","black"};
static const char *const directions[3]={"front","side","back"};
static const char *const actions[8]={"flight","landing","ground_idle","ground_attack","takeoff","breath","roar","death"};
static void strong_alpha(Image *im) {
    Color *p=im->data;
    for(int i=0;i<im->width*im->height;i++) {
        if(p[i].a<232)p[i]=BLANK;
        else p[i].a=255;
    }
}
static Image fitted(Image original,int w,int h) {
    Image frame=ImageCopy(original);ImageAlphaCrop(&frame,.1f);
    float scale=fminf((w-8.0f)/frame.width,(h-8.0f)/frame.height);
    int width=(int)(frame.width*scale+.5f),height=(int)(frame.height*scale+.5f);
    ImageResizeNN(&frame,width,height);
    Image out=GenImageColor(w,h,BLANK);
    ImageDraw(&out,frame,(Rectangle){0,0,(float)width,(float)height},
              (Rectangle){(w-width)*.5f,h-height-4.0f,(float)width,(float)height},WHITE);
    UnloadImage(frame);return out;
}
static int buildings(const char *input,const char *output) {
    const char *names[3]={"great_manor","logging_base","pest_control"};
    const char *files[3]={"great_manor_gray.png","logging_base_flat.png","pest_control.png"};
    const int widths[3]={384,256,192},heights[3]={320,256,192};
    int failed=0;
    for(int b=0;b<3;b++) {
        Image source=art_read_png(input,files[b]);if(!source.data){failed=1;continue;}
        strong_alpha(&source);
        for(int d=0;d<4;d++) {
            /* 대저택의 생성본은 정면/후면이 넓어서 각 시안 사이 실제 공백을 경계로 사용합니다. */
            const float cuts[5]={0,.3117f,.4917f,.7887f,1};
            int x0=b==0?(int)(source.width*cuts[d]):d*source.width/4;
            int x1=b==0?(int)(source.width*cuts[d+1]):(d+1)*source.width/4;
            Image cell=ImageFromImage(source,(Rectangle){(float)x0,0,(float)(x1-x0),(float)source.height});
            Image packed=fitted(cell,widths[b],heights[b]);char name[128];
            snprintf(name,sizeof(name),"%s_%s.png",names[b],turns[d]);art_save_png(output,name,packed);
            if(d==0)for(int preview=0;preview<2;preview++) {
                Image icon=fitted(cell,preview?128:64,preview?128:64);
                snprintf(name,sizeof(name),"%s_%s.png",preview?"preview":"build",names[b]);art_save_png(output,name,icon);UnloadImage(icon);
            }
            UnloadImage(packed);UnloadImage(cell);
        }
        UnloadImage(source);
    }
    return failed;
}
static int dragons(const char *input,const char *output) {
    int failed=0;
    for(int skin=0;skin<3;skin++)for(int direction=0;direction<3;direction++)for(int action=0;action<8;action++) {
        char name[256],source_name[256];
        snprintf(source_name,sizeof(source_name),"dragons/%s/%s/%s.png",skins[skin],directions[direction],actions[action]);
        Image source=art_read_png(input,source_name);if(!source.data){failed=1;continue;}
        strong_alpha(&source);
        Image atlas=GenImageColor(2560,256,BLANK);
        float scale=fminf(312.0f/(source.width/4.0f),248.0f/(source.height/2.0f));
        for(int f=0;f<8;f++) {
            int x0=(f%4)*source.width/4,x1=(f%4+1)*source.width/4;
            int y0=(f/4)*source.height/2,y1=(f/4+1)*source.height/2;
            Image cell=ImageFromImage(source,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
            int width=(int)(cell.width*scale+.5f),height=(int)(cell.height*scale+.5f);
            ImageResizeNN(&cell,width,height);
            ImageDraw(&atlas,cell,(Rectangle){0,0,(float)width,(float)height},
                      (Rectangle){f*320.0f+(320-width)*.5f,(256-height)*.5f,(float)width,(float)height},WHITE);
            UnloadImage(cell);
        }
        snprintf(name,sizeof(name),"dragon_%s_%s_%s.png",skins[skin],directions[direction],actions[action]);
        art_save_png(output,name,atlas);UnloadImage(atlas);UnloadImage(source);
    }
    return failed;
}
/* 같은 인물의 걷기·포획 전 방향을 함께 측정해 도구를 들 때 몸집이 바뀌지 않게 합니다. */
static int pest_uniform(const char *input,const char *output) {
    const char *hair[6]={"brown","blond","black","red","silver","navy"};
    Image atlas=GenImageColor(2304,4608,BLANK);int failed=0;
    for(int h=0;h<6;h++)for(int v=1;v<=4;v++) {
        Image sources[2]={{0}};
        for(int action=0;action<2;action++) {
            char file[160];snprintf(file,sizeof(file),"pest_uniforms/%s_%d_%s.png",hair[h],v,action?"work":"walk");
            sources[action]=art_read_png(input,file);
            if(!sources[action].data)failed=1;else strong_alpha(&sources[action]);
        }
        if(!sources[0].data || !sources[1].data){UnloadImage(sources[0]);UnloadImage(sources[1]);continue;}
        for(int sex=0;sex<2;sex++) {
            Image cells[24];int maximum=1;
            for(int action=0;action<2;action++)for(int d=0;d<3;d++)for(int f=0;f<4;f++) {
                Image source=sources[action];int x0=f*source.width/4,x1=(f+1)*source.width/4;
                int row=sex*3+d,y0=row*source.height/6,y1=(row+1)*source.height/6;
                Image cell=ImageFromImage(source,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
                ImageAlphaCrop(&cell,.1f);int m=cell.width>cell.height?cell.width:cell.height;if(m>maximum)maximum=m;
                cells[action*12+d*4+f]=cell;
            }
            int row=v==1?h*2+sex:12+h*6+(v-2)*2+sex;
            for(int action=0;action<2;action++)for(int d=0;d<3;d++)for(int f=0;f<4;f++) {
                Image cell=cells[action*12+d*4+f];int w=(int)(cell.width*92.0f/maximum+.5f),height=(int)(cell.height*92.0f/maximum+.5f);
                if(w<1 || height<1){failed=1;UnloadImage(cell);continue;}
                ImageResizeNN(&cell,w,height);
                ImageDraw(&atlas,cell,(Rectangle){0,0,(float)w,(float)height},
                    (Rectangle){(d*8+action*4+f)*96.0f+(96-w)*.5f,(row+1)*96.0f-2-height,(float)w,(float)height},WHITE);
                UnloadImage(cell);
            }
        }
        UnloadImage(sources[0]);UnloadImage(sources[1]);
    }
    art_save_png(output,"uniform_pest_control.png",atlas);UnloadImage(atlas);return failed;
}
static int effect_sheet(const char *input,const char *output,const char *file,const char *name,int columns,int rows,int count,int size,int solid) {
    Image source=art_read_png(input,file);if(!source.data)return 1;
    if(solid)strong_alpha(&source);else {Color *p=source.data;for(int i=0;i<source.width*source.height;i++)if(p[i].a<16)p[i]=BLANK;}
    Image atlas=GenImageColor(size*count,size,BLANK);
    float scale=fminf((size-8.0f)/(source.width/(float)columns),(size-8.0f)/(source.height/(float)rows));
    for(int f=0;f<count;f++) {
        int x0=f%columns*source.width/columns,x1=(f%columns+1)*source.width/columns;
        int y0=f/columns*source.height/rows,y1=(f/columns+1)*source.height/rows;
        Image cell=ImageFromImage(source,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
        int w=(int)(cell.width*scale+.5f),h=(int)(cell.height*scale+.5f);ImageResizeNN(&cell,w,h);
        ImageDraw(&atlas,cell,(Rectangle){0,0,(float)w,(float)h},(Rectangle){f*(float)size+(size-w)*.5f,(size-h)*.5f,(float)w,(float)h},WHITE);UnloadImage(cell);
    }
    art_save_png(output,name,atlas);UnloadImage(atlas);UnloadImage(source);return 0;
}
static int pest_effects(const char *input,const char *output) {
    int failed=0;
    Image rats=art_read_png(input,"effects/rat_idle_walk.png");
    if(!rats.data)failed=1;else {
        strong_alpha(&rats);
        /* 이동과 대기 모두 같은 원화 축척을 사용합니다. */
        float scale=fminf(28.0f/(rats.width/4.0f),28.0f/(rats.height/2.0f));
        for(int action=0;action<2;action++) {
            Image atlas=GenImageColor(128,32,BLANK);
            for(int f=0;f<4;f++) {
                int x0=f*rats.width/4,x1=(f+1)*rats.width/4,y0=action*rats.height/2,y1=(action+1)*rats.height/2;
                Image cell=ImageFromImage(rats,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
                int w=(int)(cell.width*scale+.5f),h=(int)(cell.height*scale+.5f);ImageResizeNN(&cell,w,h);
                ImageDraw(&atlas,cell,(Rectangle){0,0,(float)w,(float)h},(Rectangle){f*32.0f+(32-w)*.5f,(32-h)*.5f,(float)w,(float)h},WHITE);UnloadImage(cell);
            }
            art_save_png(output,action?"rat_walk.png":"rat_idle.png",atlas);UnloadImage(atlas);
        }
        UnloadImage(rats);
    }
    failed|=effect_sheet(input,output,"effects/rat_remove.png","rat_remove.png",2,2,4,64,0);
    Image variants=art_read_png(input,"effects/rat_variants.png");
    if(!variants.data)failed=1;else {
        Color *p=variants.data;for(int i=0;i<variants.width*variants.height;i++)
            if(p[i].a<248)p[i]=BLANK;else p[i].a=255;
        float scale=fminf(28.0f/(variants.width/4.0f),28.0f/(variants.height/4.0f));
        for(int action=0;action<2;action++){
            Image atlas=GenImageColor(128,64,BLANK);
            for(int color=0;color<2;color++)for(int f=0;f<4;f++){
                int x0=f*variants.width/4,x1=(f+1)*variants.width/4;
                int y0=(color*2+action)*variants.height/4,y1=(color*2+action+1)*variants.height/4;
                Image cell=ImageFromImage(variants,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
                int w=(int)(cell.width*scale+.5f),h=(int)(cell.height*scale+.5f);ImageResizeNN(&cell,w,h);
                ImageDraw(&atlas,cell,(Rectangle){0,0,(float)w,(float)h},(Rectangle){f*32.0f+(32-w)*.5f,color*32.0f+(32-h)*.5f,(float)w,(float)h},WHITE);UnloadImage(cell);
            }
            art_save_png(output,action?"rat_variant_walk.png":"rat_variant_idle.png",atlas);UnloadImage(atlas);
        }
        UnloadImage(variants);
    }
    failed|=effect_sheet(input,output,"effects/dragon_shadow.png","dragon_shadow.png",2,2,4,256,0);
    const char *names[3]={"dragon_landing_dust","dragon_takeoff_dust","dragon_ground_impact"};
    for(int i=0;i<3;i++){char file[160],name[100];snprintf(file,sizeof(file),"effects/%s.png",names[i]);snprintf(name,sizeof(name),"%s.png",names[i]);failed|=effect_sheet(input,output,file,name,4,2,8,128,0);}
    Image icons=art_read_png(input,"effects/pest_icons.png");if(!icons.data)failed=1;else {
        const char *names0[5]={"icon_rat","icon_pest_control","icon_pest_patrol","status_logging_base","status_pest_control"};strong_alpha(&icons);
        for(int i=0;i<5;i++){
            int x0=i%3*icons.width/3,x1=(i%3+1)*icons.width/3,y0=i/3*icons.height/2,y1=(i/3+1)*icons.height/2;
            Image cell=ImageFromImage(icons,(Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)}),packed=fitted(cell,i>=3?32:64,i>=3?32:64);char name[128];snprintf(name,sizeof(name),"%s.png",names0[i]);art_save_png(output,name,packed);UnloadImage(packed);UnloadImage(cell);
        }
        UnloadImage(icons);
    }
    return failed;
}
int art_settlement(const char *input,const char *output,int flags) {
    int failed=0;
    if(flags&1)failed|=buildings(input,output);
    if(flags&2)failed|=dragons(input,output);
    if(flags&4)failed|=pest_uniform(input,output);
    if(flags&8)failed|=pest_effects(input,output);
    return failed;
}
