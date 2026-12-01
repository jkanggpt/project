/* 픽셀 보존·빈 셀·신규 프레임·고정 회전축을 실제 발행 PNG로 검사합니다. */
#include "raylib.h"
#include "shoreline.h"
#include "storage.h"
#include "sprite_layout.h"
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixtures/wildlife_pixels.h"
static int errors;
static Image load(const char *dir, const char *relative) {
    char path[GAME_PATH_BYTES];
    int size = 0;
    Image im = {0};
    if (!game_join_path(path, sizeof(path), dir, relative)) {
        errors++;
        return im;
    }
    unsigned char *bytes = game_read_bytes(path, &size);
    if (bytes) {
        im = LoadImageFromMemory(".png", bytes, size);
        free(bytes);
    }
    if (!im.data) {
        fprintf(stderr, "Missing art: %s\n", path);
        errors++;
    } else
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return im;
}
static uint64_t hash(Image im, int x, int y, int w, int h, int skip) {
    uint64_t value = UINT64_C(14695981039346656037);
    Color *p = im.data;
    for (int yy = y; yy < y + h; yy++) {
        if (skip >= 0 && yy / 96 == skip)
            continue;
        for (int xx = x; xx < x + w; xx++) {
            Color c = p[(size_t)yy * im.width + xx];
            unsigned char rgba[4] = {c.r, c.g, c.b, c.a};
            for (int k = 0; k < 4; k++) {
                value ^= rgba[k];
                value *= UINT64_C(1099511628211);
            }
        }
    }
    return value;
}
static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "Art contract: %s\n", message);
        errors++;
    }
}
/* 다른 행의 발끝이 공격 자세 위에 얇은 선으로 끼어들지 않아야 합니다. */
static void attack_rows(Image im) {
    Color *pixels = im.data;
    for (int row = 0; row < im.height / 96; row++)
        for (int frame = 0; frame < 4; frame++) {
            int counts[96] = {0};
            for (int y = 0; y < 96; y++)
                for (int x = 0; x < 96; x++)
                    counts[y] += pixels[(size_t)(row * 96 + y) * im.width + frame * 96 + x].a > 0;
            int first = 0, end, next, total = 0;
            while (first < 96 && !counts[first])
                first++;
            end = first;
            while (end < 96 && counts[end])
                total += counts[end++];
            next = end;
            while (next < 96 && !counts[next])
                next++;
            require(!(end - first <= 2 && total <= 64 && next - end >= 8 && next < 96),
                    "neighboring row leaves a floating line above attack");
        }
}
static void frames(Image im, int first, int rows) {
    if (!im.data)
        return;
    for (int r = first; r < first + rows; r++) {
        uint64_t previous = 0;
        for (int f = 0; f < 4; f++) {
            Image cell = ImageFromImage(im, (Rectangle){f * 96.0f, r * 96.0f, 96, 96});
            require(GetImageAlphaBorder(cell, .1f).width > 0, "empty animation cell");
            uint64_t now = hash(cell, 0, 0, 96, 96, -1);
            if (f)
                require(now != previous, "frozen consecutive animation frames");
            previous = now;
            UnloadImage(cell);
        }
    }
}
static void resident_cells(const char *dir) {
    const char *files[5] = {"units/villagers.png", "units/uniform_camp.png", "units/uniform_lodge.png",
                            "units/uniform_barracks.png", "units/uniform_garrison.png"};
    for (int file = 0; file < 5; file++) {
        Image im = load(dir, files[file]);
        if (!im.data)
            continue;
        int columns = file ? 24 : 12;
        require(im.width == columns * 96 && im.height == 48 * 96, "resident atlas geometry");
        Color *pixels = im.data;
        int incomplete = 0, edge = 0, partial = 0, light_gear = 0;
        for (int row = 0; row < 48; row++)
            for (int col = 0; col < columns; col++) {
                int opaque = 0;
                for (int y = 0; y < 96; y++)
                    for (int x = 0; x < 96; x++) {
                        Color c = pixels[(size_t)(row * 96 + y) * im.width + col * 96 + x];
                        opaque += c.a > 0;
                        partial += c.a > 0 && c.a < 255;
                        edge += c.a > 0 && (x < 2 || x >= 94 || y < 2 || y >= 94);
                        light_gear += c.a && c.r > 190 && c.g > 190 && c.b > 190;
                    }
                incomplete += opaque < 100 || opaque > 96 * 96 * 3 / 4;
            }
        require(!incomplete, "missing resident or opaque background rectangle");
        require(!edge, "resident bleeds across cell boundary");
        require(!partial, "resident matte remains semitransparent");
        require(light_gear > 100, "white clothes and metal highlights lost");
        UnloadImage(im);
    }
}
static Color curved_pixel(Image *pages,int cold,int material,int mask,int variant,int x,int y) {
    int corner=y<16?(x<16?0:1):(x<16?3:2),shape=game_shore_shape(mask,corner);
    if(shape<0)return BLANK;
    int index=game_shore_index(cold,material,shape,variant),page=index/3136,slot=index%3136;
    return ((Color*)pages[page].data)[(slot/56*36+2+y)*pages[page].width+slot%56*36+2+x];
}
static void shoreline_contracts(const char *dir,const char *review_path) {
    Image pages[2]={load(dir,"terrain/curved_shores_0.png"),load(dir,"terrain/curved_shores_1.png")};
    if(!pages[0].data||!pages[1].data)return;
    require(pages[0].width==2016&&pages[0].height==2016&&pages[1].width==2016&&pages[1].height==468,"3840 padded shoreline cells on two bounded pages");
    size_t bytes=(size_t)(pages[0].width*pages[0].height+pages[1].width*pages[1].height)*4;
    require(bytes<=32*1024*1024,"shoreline VRAM budget");
    for(int cold=0;cold<2;cold++)for(int material=0;material<10;material++)for(int shape=0;shape<48;shape++)for(int variant=0;variant<4;variant++) {
        int index=game_shore_index(cold,material,shape,variant),page=index/3136,slot=index%3136,solid=0,clear=0;
        for(int y=0;y<32;y++)for(int x=0;x<32;x++) {
            Color c=((Color*)pages[page].data)[(slot/56*36+2+y)*pages[page].width+slot%56*36+2+x];
            solid+=c.a>0;clear+=c.a==0;
        }
        require(solid>=8&&clear>=8,"every one of3840 shore cells has drawn coast and open water");
    }
    for(int corner=0;corner<4;corner++) {
        static const int diagonals[4]={7,4,5,6};int mask=1<<diagonals[corner],count=0;
        int left=corner==1||corner==2?16:0,top=corner>=2?16:0;
        for(int y=top;y<top+16;y++)for(int x=left;x<left+16;x++)count+=curved_pixel(pages,0,0,mask,0,x,y).a>0;
        require(count>=8,"isolated diagonal land must draw a visible curved shoreline");
    }
    int cases=0;
    for(int cold=0;cold<2;cold++)for(int material=0;material<10;material++)for(int mask=0;mask<256;mask++)for(int variant=0;variant<4;variant++) {
        for(int corner=0;corner<4;corner++){int shape=game_shore_shape(mask,corner);require(shape>=-1&&shape<48,"all 256 masks map to valid drawn fragments");}
        require(curved_pixel(pages,cold,material,mask,variant,16,16).a==0,"lake center remains water");
        for(int n=0;n<32;n++) {
            Color top=curved_pixel(pages,cold,material,mask,variant,n,0);
            Color top2=curved_pixel(pages,cold,material,mask,(variant+1)%4,n,0);
            require(top.a==top2.a,"variant-independent edge contact");
        }
        cases++;
    }
    if(review_path) {
        Image review=GenImageColor(1024,640,(Color){29,110,139,255});
        for(int cold=0;cold<2;cold++)for(int mat=0;mat<10;mat++)for(int mask=1;mask<=16;mask++)
            for(int y=0;y<32;y++)for(int x=0;x<32;x++){
                Color c=curved_pixel(pages,cold,mat,mask==16?255:mask,mask%4,x,y);
                if(c.a)((Color*)review.data)[(mat*64+y*2)*review.width+cold*512+(mask-1)*32+x]=c;
            }
        int length=0;unsigned char *png=ExportImageToMemory(review,".png",&length);
        require(png&&game_write_bytes(review_path,png,(size_t)length),"curved shore review export");MemFree(png);UnloadImage(review);
    }
    printf("CURVED SHORE: cells=3840 masks=256 cases=%d bytes=%zu\n",cases,bytes);
    UnloadImage(pages[0]);UnloadImage(pages[1]);
}
static void boss_contracts(const char *dir) {
    const char *skins[3]={"red","ancient","black"},*directions[3]={"front","side","back"};
    const char *motions[8]={"flight","landing","ground_idle","ground_attack","takeoff","breath","roar","death"};
    for(int skin=0;skin<3;skin++)for(int direction=0;direction<3;direction++)for(int motion=0;motion<8;motion++) {
        char file[160];snprintf(file,sizeof(file),"boss/dragon_full/%s/%s/%s.png",skins[skin],directions[direction],motions[motion]);
        Image im=load(dir,file);if(!im.data)continue;
        require(im.width==2560 && im.height==256,"whole dragon eight-frame geometry");
        uint64_t first=0;int changed=0;
        if(im.width==2560 && im.height==256)for(int frame=0;frame<8;frame++) {
            int solid=0,clear=0;
            for(int y=0;y<256;y++)for(int x=0;x<320;x++){
                Color c=((Color*)im.data)[y*im.width+frame*320+x];solid+=c.a>=232;clear+=c.a==0;
                if(x<3||y<3||x>=317||y>=253)require(!c.a,"whole dragon transparent gutter");
                require(c.a || (!c.r&&!c.g&&!c.b),"transparent dragon pixel retains matte color");
            }
            require(solid>100 && clear>100,"complete opaque dragon and clear background in every frame");
            uint64_t h=hash(im,frame*320,0,320,256,-1);if(!frame)first=h;else changed|=h!=first;
        }
        require(changed,"whole dragon action must animate");UnloadImage(im);
    }
    puts("DRAGON ART: 72 whole-body sheets, 576 action frames, no separate body parts");
}
static void variant_scale_contracts(const char *dir) {
    Image walk = load(dir, "animals/variants_walk.png"), attack = load(dir, "animals/variants_attack.png");
    if (!walk.data || !attack.data)
        return;
    for (int row = 0; row < 9; row++) {
        int area[2] = {0};
        Image actions[2] = {walk, attack};
        for (int a = 0; a < 2; a++)
            for (int y = row * 96; y < (row + 1) * 96; y++)
                for (int x = 0; x < 384; x++)
                    area[a] += ((Color *)actions[a].data)[y * 384 + x].a >= 128;
        float ratio = area[0] ? (float)area[1] / area[0] : 0;
        printf("VARIANT SCALE: row=%d attack/walk=%.3f\n", row, (double)ratio);
        require(ratio > .92f && ratio < 1.08f, "attack body scale must match walking body scale");
    }
    UnloadImage(walk);
    UnloadImage(attack);
}
static void fishing_net_contracts(const char *dir, const char *review_path) {
    Image review = review_path ? GenImageColor(1152, 1152, (Color){35, 88, 110, 255}) : (Image){0};
    for (int kind = 0; kind < 2; kind++)
        for (int facing = 0; facing < 4; facing++) {
            int row = (int[]){2, 1, 0, 3}[facing];
            char path[96];
            snprintf(path, sizeof(path), "boats/fishing_%s_boat_%d.png", kind ? "large" : "small", row);
            Image boat = load(dir, path);
            snprintf(path, sizeof(path), "boats/%s_net_%d.png", kind ? "large" : "small", row);
            Image nets = load(dir, path);
            if (!boat.data || !nets.data)
                continue;
            Image hull = ImageFromImage(boat, (Rectangle){0, 0, 128, 128});
            Rectangle h = GetImageAlphaBorder(hull, .1f);
            float size = kind ? 42.0f : 34.0f, ns = kind ? 38.0f : 31.0f;
            GameSpriteBox bounds = {h.x * size / 128, h.y * size / 128, h.width * size / 128,
                                    h.height * size / 128};
            for (int frame = 0; frame < 8; frame++) {
                Image cell = ImageFromImage(nets, (Rectangle){frame * 128.0f, 0, 128, 128});
                Rectangle n = GetImageAlphaBorder(cell, .1f);
                GameSpriteBox box = game_boat_net(bounds, facing, n.width * ns / 128, n.height * ns / 128);
                float intersection_w = fminf(bounds.x + bounds.w, box.x + box.w) - fmaxf(bounds.x, box.x),
                      intersection_h = fminf(bounds.y + bounds.h, box.y + box.h) - fmaxf(bounds.y, box.y);
                require(n.width > 0 && n.height > 0, "empty fishing net frame");
                require(intersection_w < .001f || intersection_h < .001f, "net overlaps hull silhouette");
                if (review.data) {
                    float left = fminf(0, box.x), top = fminf(0, box.y), right = fmaxf(size, box.x + box.w),
                          bottom = fmaxf(size, box.y + box.h);
                    float ox = frame * 144.0f + 72 - (left + right) * .675f,
                          oy = (kind * 4 + facing) * 144.0f + 72 - (top + bottom) * .675f;
                    ImageDraw(&review, boat, (Rectangle){0, 0, 128, 128},
                              (Rectangle){ox, oy, size * 1.35f, size * 1.35f}, WHITE);
                    ImageDraw(
                        &review, cell, n,
                        (Rectangle){ox + box.x * 1.35f, oy + box.y * 1.35f, box.w * 1.35f, box.h * 1.35f},
                        WHITE);
                }
                UnloadImage(cell);
            }
            UnloadImage(hull);
            UnloadImage(boat);
            UnloadImage(nets);
        }
    if (review.data) {
        int size = 0;
        unsigned char *png = ExportImageToMemory(review, ".png", &size);
        require(png && game_write_bytes(review_path, png, (size_t)size), "net review export");
        MemFree(png);
        UnloadImage(review);
    }
    puts("FISHING NETS: two boats x four facings x eight actual frames");
}
/* 셰이더 계약만으로 잡히지 않는 클래식 화면 전체의 불투명 안개 덮임을 검사합니다. */
static int classic_scene(const char *path) {
    int size = 0;
    unsigned char *bytes = game_read_bytes(path, &size);
    Image scene = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes);
    if (!scene.data)
        return 1;
    ImageFormat(&scene, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int samples = 0, painted = 0, terrain = 0;
    for (int y = 160; y < scene.height - 260; y += 2)
        for (int x = scene.width / 4; x < scene.width - 360; x += 2) {
            Color c = ((Color *)scene.data)[y * scene.width + x];
            painted += abs(c.r - 45) + abs(c.g - 57) + abs(c.b - 65) > 12;
            terrain += c.g > c.r + 4 && c.g > c.b + 4;
            samples++;
        }
    require(samples > 1000 && painted > samples / 2 && terrain > samples / 10,
            "classic world hidden by opaque fallback fog or blank screen");
    printf("CLASSIC SCENE: painted=%d terrain=%d samples=%d errors=%d\n", painted, terrain, samples, errors);
    UnloadImage(scene);
    return errors ? 1 : 0;
}
static void settlement_art(const char *dir) {
    Image im=load(dir,"units/uniform_pest_control.png");
    if(im.data){
        require(im.width==2304 && im.height==4608,"pest uniform geometry");
        Color *p=im.data;
        for(int row=0;row<48;row++)for(int col=0;col<24;col++){
            int visible=0;
            for(int y=0;y<96;y++)for(int x=0;x<96;x++){
                Color c=p[(size_t)(row*96+y)*im.width+col*96+x];
                visible+=c.a>0;
                require(c.a==0 || c.a==255,"pest uniform hard alpha");
                if(x<2||y<2||x>=94||y>=94)require(c.a==0,"pest uniform cell gutter");
                if(!c.a)require(!(c.r|c.g|c.b),"pest uniform transparent RGB");
            }
            require(visible>=100 && visible<6800,"pest uniform missing figure or opaque backdrop");
        }
        UnloadImage(im);
    }
    im=load(dir,"terrain/land_shore_blend_0.png");
    if(im.data){
        require(im.width==2016 && im.height==1044,"land shore atlas geometry");
        Color *p=im.data;
        for(int index=0;index<1624;index++){
            int blank=index<1152?((index/8)%16==0):index>=1368?((index-1368)/4)%16==0:0;
            int band=index<1368?index%2:0,visible=0;
            for(int y=0;y<36;y++)for(int x=0;x<36;x++){
                Color c=p[(size_t)(index/56*36+y)*im.width+index%56*36+x];
                if(x<2||y<2||x>=34||y>=34)require(!c.a,"land shore padding");
                require(c.a<=(band?76:166),"land shore opacity cap");
                if(blank)require(!c.a,"reserved land shore mask0 must be blank");
                visible+=c.a>0;
            }
            if(!blank)require(visible>30,"land shore empty active cell");
        }
        UnloadImage(im);
    }
    im=load(dir,"terrain/biome_gpu_detail.png");
    if(im.data){
        require(im.width==256 && im.height==576,"GPU biome detail36cells");
        for(int row=0;row<9;row++)for(int col=1;col<4;col++)
            require(hash(im,col*64,row*64,64,64,-1)!=hash(im,(col-1)*64,row*64,64,64,-1),"GPU biome variants must differ");
        UnloadImage(im);
    }
    const char *rats[2]={"animals/rat_variant_idle.png","animals/rat_variant_walk.png"};
    for(int action=0;action<2;action++){
        Image rat=load(dir,rats[action]);if(!rat.data)continue;
        require(rat.width==128 && rat.height==64,"rat color variant geometry");Color *p=rat.data;
        long light[2]={0},samples[2]={0};
        for(int row=0;row<2;row++)for(int f=0;f<4;f++){
            int seen=0;
            for(int y=0;y<32;y++)for(int x=0;x<32;x++){
                Color c=p[(size_t)(row*32+y)*128+f*32+x];seen+=c.a>0;
                if(x<2||y<2||x>=30||y>=30)require(!c.a,"rat variant gutter");
                if(c.a){light[row]+=c.r+c.g+c.b;samples[row]++;}
            }
            require(seen>20 && seen<600,"rat variant absent or opaque background");
        }
        require(samples[0]>0 && samples[1]>0 && light[1]/samples[1]>light[0]/samples[0]+90,"white rat fur must stay opaque and light");
        UnloadImage(rat);
    }
    puts("SETTLEMENT ART: 1152 uniforms, 1624 land shore cells, 36 GPU biome textures, three rat coats");
}

static int run(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    const char *dir = argc > 1 ? argv[1] : "game/assets";
    if (argc > 3 && !strcmp(argv[2], "--classic-scene"))
        return classic_scene(argv[3]);
    if (argc > 3 && !strcmp(argv[2], "--references")) {
        const int kinds[8] = {15, 12, 37, 11, 4, 14, 13, 0};
        Image walk = load(dir, "animals/walk.png"), attack = load(dir, "animals/attack.png"),
              swim = load(dir, "animals/swim.png");
        if (!walk.data || !attack.data || !swim.data)
            return 1;
        for (int i = 0; i < 8; i++) {
            int kind = kinds[i], rows = kind == 0 ? 1 : kind == 13 ? 3 : 2;
            Image result = GenImageColor(384, 96 * rows, BLANK);
            Image sources[3] = {walk, attack, swim};
            for (int row = 0; row < rows; row++) {
                Color *source = sources[row].data, *destination = result.data;
                memcpy(destination + (size_t)row * 96 * 384, source + (size_t)kind * 96 * 384,
                       (size_t)96 * 384 * sizeof(Color));
            }
            char file[64], path[GAME_PATH_BYTES];
            snprintf(file, sizeof(file), "kind_%d.png", kind);
            game_join_path(path, sizeof(path), argv[3], file);
            int size = 0;
            unsigned char *bytes = ExportImageToMemory(result, ".png", &size);
            if (!bytes || !game_write_bytes(path, bytes, (size_t)size))
                errors++;
            if (bytes)
                MemFree(bytes);
            UnloadImage(result);
        }
        UnloadImage(walk);
        UnloadImage(attack);
        UnloadImage(swim);
        return errors ? 1 : 0;
    }
    const char *files[4] = {"walk.png", "attack.png", "swim.png", "young.png"};
    int record = argc > 2 && !strcmp(argv[2], "--record");
    for (int k = 0; k < 4; k++) {
        char path[80];
        snprintf(path, sizeof(path), record ? "%s" : "animals/%s", files[k]);
        Image im = load(dir, path);
        if (!im.data)
            continue;
        require(im.width == 384 && im.height == (record ? 35 : 39) * 96, "animal atlas geometry");
        if (im.width == 384 && im.height >= (35 * 96)) {
            uint64_t old = hash(im, 0, 0, 384, 35 * 96, k == 1 ? 30 : -1);
            if (record)
                printf("UINT64_C(%llu),\n", (unsigned long long)old);
            else
                require(old == ORIGINAL_PIXELS[k], "original animal pixels changed");
        }
        if (!record) {
            if (k == 0)
                frames(im, 35, 4);
            if (k == 1) {
                frames(im, 30, 1);
                frames(im, 37, 1);
            }
            if (k == 2)
                frames(im, 36, 1);
            if (k == 3) {
                Color *p = im.data;
                for (int i = 35 * 96 * 384; i < 39 * 96 * 384; i++)
                    if (p[i].a) {
                        require(0, "new wild young must stay transparent");
                        break;
                    }
            }
        }
        UnloadImage(im);
    }
    if (record)
        return errors ? 1 : 0;
    resident_cells(dir);
    boss_contracts(dir);
    shoreline_contracts(dir, argc > 3 && !strcmp(argv[2], "--shore-review") ? argv[3] : NULL);
    variant_scale_contracts(dir);
    fishing_net_contracts(dir, argc > 3 && !strcmp(argv[2], "--net-review") ? argv[3] : NULL);
    {
        Image work = load(dir, "effects/work.png");
        require(work.data && work.width == 256 && work.height == 1472, "work effect atlas geometry");
        if (work.data && work.width == 256 && work.height == 1472) {
            for (int kind = 1; kind <= 23; kind++) {
                if (kind == 9)
                    continue;
                uint64_t previous = 0;
                for (int f = 0; f < 4; f++) {
                    Image cell = ImageFromImage(work, (Rectangle){f * 64.0f, (kind - 1) * 64.0f, 64, 64});
                    Rectangle b = GetImageAlphaBorder(cell, .06f);
                    require(b.width > 1 && b.height > 1, "empty work effect frame");
                    require(b.x >= 3 && b.y >= 3 && b.x + b.width <= 61 && b.y + b.height <= 61,
                            "work effect bleeds into neighboring cell");
                    uint64_t now = hash(cell, 0, 0, 64, 64, -1);
                    if (f)
                        require(now != previous, "frozen work effect animation");
                    previous = now;
                    Color *p = cell.data;
                    for (int i = 0; i < 64 * 64; i++)
                        require(p[i].a || (!p[i].r && !p[i].g && !p[i].b),
                                "color remains in transparent work background");
                    UnloadImage(cell);
                }
            }
            puts("WORK EFFECTS: 22 types x four frames, transparent padding and backgrounds checked");
        }
        if (work.data)
            UnloadImage(work);
    }
    settlement_art(dir);
    const char *variants[3] = {"animals/variants_walk.png", "animals/variants_attack.png",
                               "animals/variants_swim.png"};
    const int counts[3] = {10, 9, 1};
    for (int i = 0; i < 3; i++) {
        Image im = load(dir, variants[i]);
        if (im.data) {
            require(im.width == 384 && im.height == counts[i] * 96, "variant geometry");
            frames(im, 0, counts[i]);
            if (i == 1)
                attack_rows(im);
            UnloadImage(im);
        }
    }
    for (int kind = 0; kind < 2; kind++)
        for (int r = 0; r < 4; r++) {
            char path[96];
            snprintf(path, sizeof(path), "buildings/%s_%d.png", kind ? "irrigated_wheel" : "windmill_blades",
                     r);
            Image im = load(dir, path);
            if (!im.data)
                continue;
            int size = kind ? 128 : 256;
            require(im.width == size * 3 && im.height == size, "rotor must have three frames");
            if (im.width == size * 3 && im.height == size) {
                Color *p = im.data;
                Color hub = p[(size_t)(size / 2) * im.width + size / 2];
                uint64_t last = 0;
                int first_height = 0;
                for (int f = 0; f < 3; f++) {
                    Color center = p[(size_t)(size / 2) * im.width + f * size + size / 2];
                    require(!memcmp(&hub, &center, sizeof(hub)) && center.a > 0, "rotor hub drift");
                    uint64_t now = hash(im, f * size, 0, size, size, -1);
                    if (f)
                        require(now != last, "frozen rotor frame");
                    last = now;
                    Image cell =
                        ImageFromImage(im, (Rectangle){f * (float)size, 0, (float)size, (float)size});
                    Rectangle b = GetImageAlphaBorder(cell, .1f);
                    if (!kind && (r & 1)) {
                        require(b.width <= size * .12f + 2, "windmill side is too wide");
                        if (!f)
                            first_height = (int)b.height;
                        else if (f == 1)
                            require((int)b.height != first_height, "windmill side height does not move");
                    }
                    UnloadImage(cell);
                }
            }
            UnloadImage(im);
        }
    printf("ART CONTRACTS: original rows / 108 new cells / 24 rotor frames; errors=%d\n", errors);
    return errors ? 1 : 0;
}
int main(int argc, char **argv) {
    GameArguments args;
    if (!game_arguments(&args, argc, argv))
        return 2;
    int result = run(args.count, args.values);
    game_arguments_free(&args);
    return result;
}
