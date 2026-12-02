in vec2 groundWorld;
uniform vec2 uMap;
uniform float uTime; /* uniform float uTime 셰이더 입력·출력 인터페이스를 선언함 */
uniform int uBiomeArt;
uniform sampler2D uBiomeAlbedo,uBiomeNormal,uBiomeSurface;
uniform int uWater; /* uniform int uWater 셰이더 입력·출력 인터페이스를 선언함 */
uniform sampler2D uWaves;
layout(std430,binding=6) readonly buffer GroundCasters { Caster groundCasters[]; };
uniform int uGroundCasterCount; /* uniform int uGroundCasterCount 셰이더 입력·출력 인터페이스를 선언함 */
struct Footprint { vec4 rect; vec4 settings; };
layout(std430,binding=7) readonly buffer Footprints { Footprint footprints[]; };
uniform int uFootprintCount; /* uniform int uFootprintCount 셰이더 입력·출력 인터페이스를 선언함 */
uniform int uStaticGrass;
/* 멀리 본 화면(풀 묶음 인스턴스를 끈 상세 단계)의 정지한 풀 묶음입니다. 움직이는 풀과 같은 군집 잡음을
   쓰고 6×6 세계 화소 칸마다 뿌리 하나를 둡니다. 0은 풀 없음, 그 밖은 밝기 단계입니다. */
float staticTuft(vec2 p){ /* staticTuft 함수의 처리 범위를 정의함 */
    ivec2 cell=ivec2(floor(p/6.0));
    for(int dy=0;dy<=1;dy++){ /* int dy=0부터 dy<=1 동안 반복함 */
        ivec2 c=cell+ivec2(0,dy);
        uint seed=hashCell(c+ivec2(4099,-733));
        vec2 base=vec2(c)*6.0; /* 기준값(base): 초기값으로 vec2(c)*6.0 이용 */
        float cluster=noiseValue((base+3.0)/47.0),gap=noiseValue((base+3.0)/21.0+vec2(13,9));
        float cover=smoothstep(.36,.65,cluster);
        if(randomUnit(seed)>mix(.03,.95,cover*cover)*(.42+gap*.66))continue; /* randomUnit(seed)>mix(.03,.95,cover*cover)*(.42+gap*.66)이면 이번 항목을 건너뜀 */
        vec2 root=base+vec2(1.0+floor(randomUnit(seed+3u)*4.0),5.0);
        float height=3.0+floor(randomUnit(seed+5u)*4.0);
        float dx=p.x-root.x,rise=root.y-p.y; /* 가로차이(dx): 초기값으로 p.x-root.x,rise=root.y-p.y 이용 */
        if(rise<0.0||rise>=height)continue;
        float lean=randomUnit(seed+7u)>.5?1.0:-1.0;
        for(int b=-1;b<=1;b++){ /* int b=-1부터 b<=1 동안 반복함 */
            float h=height-abs(float(b));
            float x=float(b)*(1.0+floor(rise/3.0))+(rise>=h-1.0?lean*0.0:0.0);
            if(abs(dx-x)<.5&&rise<h)return 1.0+rise/h; /* abs(dx-x)<.5&&rise<h 조건에 따라 분기함 */
        }
    }
    return 0.0; /* 0 반환 */
}
/* 둥근 사각형까지의 부호 거리(안쪽 음수). */
float roundedBox(vec2 p,vec4 rect,float radius){ /* roundedBox 함수의 처리 범위를 정의함 */
    vec2 extent=rect.zw*.5,center=rect.xy+extent;
    vec2 q=abs(p-center)-extent+radius; /* q: 초기값으로 abs(p-center)-extent+radius 이용 */
    return length(max(q,vec2(0)))+min(max(q.x,q.y),0.0)-radius;
}
layout(std430,binding=5) readonly buffer FootprintCells { uvec4 footprintCells[]; }; /* layout(std430,binding=5) readonly buffer FootprintCells 배치·바인딩·실행 그룹을 지정함 */
uniform int uFootprintCells;
/* 받침 하나의 닳은 흙 정도입니다. */
float footprintAmount(int i,vec2 p,float jitter){ /* footprintAmount 함수의 처리 범위를 정의함 */
    Footprint f=footprints[i];
    if(p.x<f.rect.x-12.0||p.y<f.rect.y-12.0||p.x>f.rect.x+f.rect.z+12.0||p.y>f.rect.y+f.rect.w+12.0)return 0.0; /* p.x<f.rect.x-12.0||p.y<f.rect.y-12.0||p.x>f.rect.x+f.rect.z+12.0||p.y>f.rect.y+f.rect.w+12.0 조건에 따라 분기함 */
    bool plot=f.settings.w>.5;
    float d=roundedBox(p,f.rect,plot?2.0:min(5.0,min(f.rect.z,f.rect.w)*.4))+jitter*(plot?.6:1.0);
    float amount=1.0-smoothstep(plot?-1.0:-2.0,plot?2.5:3.5,d); /* 수량(amount): 초기값으로 1.0-smoothstep(plot?-1.0:-2.0,plot?2.5:3.5,d) 이용 */
    if(!plot){
        /* 문 앞의 밟힌 자리는 더 짙고 길쭉합니다. */
        vec2 door=(p-f.settings.yz)/vec2(5.5,4.0);
        amount=max(amount,1.0-smoothstep(.55,1.25,length(door)+jitter*.08)); /* 수량(amount): amount·1.0-smoothstep(.55,1.25,length(d… 중 큰 값 저장 */
    }
    return amount*f.settings.x; /* amount*f.settings.x 반환 */
}
/* 실제 받침과 문 앞을 따라 닳은 흙. 잡음으로 테두리를 흩고 화소 디더로 끊어 각진 사각형을 피합니다.
   칸 목록이 있으면 그 칸에 닿는 받침(최대 셋)만 봅니다. */
float footprintWear(vec2 p){ /* footprintWear 함수의 처리 범위를 정의함 */
    float wear=0.0;
    float jitter=(noiseValue(p/5.0)-.5)*3.0+(noiseValue(p/13.0+3.7)-.5)*4.5; /* jitter: 초기값으로 (noiseValue(p/5.0)-.5)*3.0+(noiseValue(p/13.0+3.7)-.5)*4.5 이용 */
    if(uFootprintCells!=0){
        ivec2 cell=ivec2(floor(p/16.0));
        uvec4 entry=footprintCells[cell.y*uMapCells.x+cell.x]; /* entry: 초기값으로 footprintCells[cell.y*uMapCells.x+cell.x] 이용 */
        if(entry.x<=3u){
            if(entry.x>0u)wear=max(wear,footprintAmount(int(entry.y),p,jitter));
            if(entry.x>1u)wear=max(wear,footprintAmount(int(entry.z),p,jitter)); /* entry.x>1u 조건에 따라 분기함 */
            if(entry.x>2u)wear=max(wear,footprintAmount(int(entry.w),p,jitter));
            return wear; /* wear 반환 */
        }
    }
    for(int i=0;i<uFootprintCount;i++)wear=max(wear,footprintAmount(i,p,jitter)); /* int i=0부터 i<uFootprintCount 동안 반복함 */
    return wear;
}
layout(location=0) out vec4 outAlbedo; /* layout(location=0) out vec4 outAlbedo 배치·바인딩·실행 그룹을 지정함 */
layout(location=1) out vec4 outNormalHeight;
layout(location=2) out vec4 outMaterial;
layout(location=3) out vec4 outOwner; /* layout(location=3) out vec4 outOwner 배치·바인딩·실행 그룹을 지정함 */
/* 흙길: 다져진 흙의 큰 얼룩, 바퀴 자국처럼 어두운 띠, 작은 자갈·흙 알갱이. */
vec3 dirtRoad(vec2 p,out vec3 normal){ /* dirtRoad 함수의 처리 범위를 정의함 */
    float patchy=noiseValue(p/9.0),fine=noiseValue(p/2.3),streak=noiseValue(vec2(p.x/23.0,p.y/1.6));
    vec3 color=paletteEarth(.42+patchy*.16+fine*.06-step(.72,streak)*.07); /* 색상(color): 초기값으로 paletteEarth 반환값 이용 */
    normal=normalize(vec3((fine-.5)*.10,(patchy-.5)*.10,1));
    uint h=hashCell(ivec2(floor(p/2.0))+ivec2(311,-97));
    if(randomUnit(h)>.955){color=paletteStone(.40+randomUnit(h+1u)*.28);normal=normalize(vec3(-.25,-.30,1));} /* randomUnit(h)>.955 조건에 따라 분기함 */
    else if(randomUnit(h+7u)>.92)color=paletteEarth(.27+randomUnit(h+9u)*.06);
    return color; /* 색상(color) 반환 */
}
/* 자갈길: 3화소 크기의 둥근 자갈 사이로 어두운 흙 틈이 보입니다. */
vec3 gravelRoad(vec2 p,out vec3 normal){ /* gravelRoad 함수의 처리 범위를 정의함 */
    vec2 grid=p/3.1;ivec2 cell=ivec2(floor(grid));
    float first=100.0,second=100.0;vec2 nearest=vec2(0);uint seed=0u; /* 첫값(first): 초기값으로 100.0,second=100.0;vec2 nearest=vec2(0);uint seed=0u 이용 */
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        ivec2 q=cell+ivec2(x,y);uint h=hashCell(q+ivec2(-1201,733));
        vec2 d=(vec2(q)+vec2(.15)+vec2(randomUnit(h),randomUnit(h+1u))*.70-grid)*3.1; /* d: 초기값으로 (vec2(q)+vec2(.15)+vec2(randomUnit(h),randomUnit(h+1u))*.70-grid)*3.1 이용 */
        float dist=dot(d,d);
        if(dist<first){second=first;first=dist;nearest=d;seed=h;}else second=min(second,dist); /* dist<first 조건에 따라 분기함 */
    }
    float edge=(sqrt(second)-sqrt(first))*.5;
    float tone=randomUnit(seed+2u); /* tone: 초기값으로 해시로 만든 0~1 난수 이용 */
    vec3 color=tone<.55?paletteStone(.40+tone*.48):tone<.85?paletteEarth(.52+tone*.20):paletteStone(.74);
    if(edge<.38){color=paletteEarth(.24+noiseValue(p/5.0)*.08);normal=vec3(0,0,1);}
    else normal=normalize(vec3(-nearest*.22,1)); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    return color;
}
/* 돌길: 흰 판석을 어긋나게 깔고 밝은 줄눈으로 나눕니다. */
vec3 flagstoneRoad(vec2 p,out vec3 normal){ /* flagstoneRoad 함수의 처리 범위를 정의함 */
    vec2 size=vec2(11.0,7.0);
    float row=floor(p.y/size.y); /* 행(row): 초기값으로 정수 방향으로 내린 값 이용 */
    vec2 local=vec2(p.x+mod(row,2.0)*size.x*.5,p.y);
    ivec2 cell=ivec2(floor(local/size));
    uint h=hashCell(cell+ivec2(907,-55)); /* 높이(h): 초기값으로 hashCell 반환값 이용 */
    vec2 inside=mod(local,size);
    float joint=min(min(inside.x,size.x-inside.x),min(inside.y,size.y-inside.y));
    float wear=noiseValue(p/17.0); /* wear: 초기값으로 noiseValue 반환값 이용 */
    vec3 color=palettePlaster(.62+randomUnit(h)*.22+wear*.08);
    if(randomUnit(hashCell(ivec2(p))+h)>.975)color=paletteStone(.62);
    normal=normalize(vec3((randomUnit(h+3u)-.5)*.10,(randomUnit(h+4u)-.5)*.10,1)); /* 법선(normal): 단위 길이로 정규화한 벡터 저장 */
    if(joint<.9){color=paletteStone(.50+wear*.10);normal=vec3(0,0,1);}
    return color; /* 색상(color) 반환 */
}
float cellularEdge(vec2 p) { /* cellularEdge 함수의 처리 범위를 정의함 */
    ivec2 at=ivec2(floor(p));vec2 f=fract(p);float a=8,b=8; /* at: 초기값으로 ivec2(floor(p));vec2 f=fract(p);float a=8,b=8 이용 */
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        ivec2 q=at+ivec2(x,y);uint h=hashCell(q);
        vec2 d=vec2(x,y)+vec2(randomUnit(h),randomUnit(h+9u))-f; /* d: 초기값으로 vec2(x,y)+vec2(randomUnit(h),randomUnit(h+9u))-f 이용 */
        float dist=length(d);
        if(dist<a){b=a;a=dist;}else b=min(b,dist); /* dist<a 조건에 따라 분기함 */
    }
    return b-a; /* b-a 반환 */
}
/* 실제 월드 바이옴을 읽고 월드 좌표의 군집을 보존합니다. */
vec3 biomeBase(int biome,vec2 p) { /* biomeBase 함수의 처리 범위를 정의함 */
    vec3 base=vec3(.443,.608,.329);
    if(biome==1)base=vec3(.204,.420,.271); /* biome==1 조건에 따라 분기함 */
    else if(biome==2)base=vec3(.341,.455,.435);
    else if(biome==3)base=vec3(.506,.510,.478);
    else if(biome==4)base=vec3(.294,.537,.494); /* 앞 조건이 아니면 biome==4)base=vec3(.294,.537,.494 조건에 따라 분기함 */
    else if(biome==5)base=vec3(.835,.871,.867);
    else if(biome==6)base=vec3(.831,.690,.443);
    else if(biome==8)base=vec3(.349,.408,.286); /* 앞 조건이 아니면 biome==8)base=vec3(.349,.408,.286 조건에 따라 분기함 */
    else if(biome==9)base=vec3(.659,.643,.416);
    float n=floor(noiseValue(p/5.0)*5.0)/4.0-.5;
    float fine=noiseValue(p/2.0)-.5; /* fine: 초기값으로 noiseValue(p/2.0)-.5 이용 */
    float pattern=biome==1||biome==2?step(.72,noiseValue(vec2(p.x/2.0,p.y/6.0)))*-.065:
                  biome==3?step(.76,noiseValue(p/3.0))*.08:
                  biome==4||biome==8?step(.60,noiseValue(p/9.0))*-.05: /* biome==4||biome==8?step(.60,noiseValue(p/9.0))*-.05 분기 진입 지점을 정의함 */
                  biome==6?sin(floor(p.y/3.0)+noiseValue(p/13.0)*4.0)*.025:
                  biome==5?step(.85,noiseValue(p/2.0))*.025:fine*.035;
    return clamp(base*(1.0+n*.16+pattern),0.0,1.0); /* base*(1.0+n*.16+pattern)의 0.0~1.0 범위 제한값 반환 */
}
vec3 biomeGround(ivec2 cell,vec2 p) { /* biomeGround 함수의 처리 범위를 정의함 */
    int biome=int((terrainAt(cell)>>9u)&15u); /* 바이옴(biome): 초기값으로 int((terrainAt(cell)>>9u)&15u) 이용 */
    vec3 base=biomeBase(biome,p);vec2 local=mod(p,16.0);
    float nearest=2.01;ivec2 chosen=cell;
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++) { /* int y=-1부터 y<=1 동안 반복함 */
        if(x==0&&y==0)continue;
        ivec2 other=cell+ivec2(x,y);uint word=terrainAt(other);
        if((word&2u)!=0u || ((word>>9u)&15u)==uint(biome))continue; /* (word&2u)!=0u || ((word>>9u)&15u)==uint(biome)이면 이번 항목을 건너뜀 */
        vec2 d=vec2(x<0?local.x:x>0?16.0-local.x:0.0,y<0?local.y:y>0?16.0-local.y:0.0);
        float distance=length(d);if(distance<nearest){nearest=distance;chosen=other;} /* 거리(distance): 초기값으로 length(d);if(distance<nearest){nearest=distance;chosen=other;} 이용 */
    }
    if(nearest<2.0){float t=(1.0-nearest/2.0)*.25;float b=bayerValue(ivec2(p));
        base=mix(base,biomeBase(int((terrainAt(chosen)>>9u)&15u),p),b<t?1.0:0.0);} /* 기준값(base): mix(base,biomeBase(int((terrainAt(chosen)>>9u)&15u),p),b<t?1.0:0.0);} 저장 */
    return base;
}
void main(){ /* main 함수의 처리 범위를 정의함 */
    vec2 p=floor(groundWorld)+.5;
    if(any(lessThan(p,vec2(0)))||any(greaterThanEqual(p,uMap)))discard;
    vec4 field=terrainField(p);float bank=field.x,road=field.y; /* 직종(field): 초기값으로 terrainField(p);float bank=field.x,road=field.y 이용 */
    uint flags=terrainAt(ivec2(floor(p/16.0)));
    float macro=noiseValue(p/67.0),cluster=noiseValue(p/19.0);
    float small=noiseValue(p/3.7); /* small: 초기값으로 noiseValue 반환값 이용 */
    float level=.51+macro*.25+floor(cluster*4.0)*.035;
    int biome=int((flags>>9u)&15u);
    vec3 color=biomeGround(ivec2(floor(p/16.0)),p),normal=vec3(0,0,1); /* 색상(color): 초기값으로 biomeGround 반환값 이용 */
    /* 건물의 풀이 없는 영역도 본래 지면의 색·질감을 이어갑니다. */
    int material=4;float roughness=.75;
    if(uBiomeArt!=0 && (flags&2u)==0u) {
        int row=biome<7?biome:biome-1; /* 행(row): 초기값으로 biome<7?biome:biome-1 이용 */
        uint choice=hashCell(ivec2(floor(p/32.0)));
        vec2 uv=(vec2(float(choice%4u)*64.0,float(clamp(row,0,8))*64.0)+mod(floor(p*2.0),64.0)+.5)/vec2(256,576);
        vec4 detail=texture(uBiomeAlbedo,uv); /* 상세도(detail): 초기값으로 텍스처 표본값 이용 */
        color=mix(color,detail.rgb,detail.a*.28);
        normal=normalize(mix(normal,texture(uBiomeNormal,uv).xyz*2.0-1.0,detail.a*.30));
        roughness=mix(.75,texture(uBiomeSurface,uv).b,detail.a*.40); /* roughness: 두 값을 보간한 결과 저장 */
    }
    /* 짧은 지피 식물도 칸별 그림 대신 월드 군집을 따릅니다. */
    uint dotSeed=hashCell(ivec2(floor(p/vec2(3,5))));
    vec2 blade=mod(p,vec2(3,5));
    if(noiseValue(p/37.0)>.60&&randomUnit(dotSeed)>.66&&blade.x<1.05&&blade.y<2.0+randomUnit(dotSeed+1u)*2.0) /* noiseValue(p/37.0)>.60&&randomUnit(dotSeed)>.66&&blade.x<1.05&&blade.y<2.0+randomUnit(dotSeed+1… 조건에 따라 분기함 */
        color*=.94;
    /* 멀리 볼 때의 정지 풀: 받침·길·물가 밖의 초지에만 둡니다. */
    if(uStaticGrass!=0&&(flags&1u)!=0u&&(flags&(16u|32u))==0u&&field.x>1.5&&field.y>2.5&&field.z>1.0){
        float tuft=staticTuft(p);
        if(tuft>0.0 && (biome==0 || biome==1 || biome==9))color*=.84+(tuft-1.0)*.16; /* tuft>0.0 && (biome==0 || biome==1 || biome==9) 조건에 따라 분기함 */
    }
    if(field.z<3.0){
        vec3 rock=paletteStone(.35+small*.24+macro*.12); /* rock: 초기값으로 paletteStone 반환값 이용 */
        color=mix(rock,color,smoothstep(-2.0,3.0,field.z));
    }
    float wetGrass=step(.53,noiseValue(p/91.0+5.0)); /* wetGrass: 초기값으로 step 반환값 이용 */
    float shoreWidth=mix(7.0,3.0,wetGrass);
    if(bank<shoreWidth&&bank>=0.0){
        vec3 sand=paletteEarth(.50+cluster*.25); /* sand: 초기값으로 paletteEarth 반환값 이용 */
        vec3 wet=paletteEarth(.26+cluster*.12);
        if(field.z<4.0||noiseValue(p/91.0+17.0)>.62){
            sand=paletteStone(.45+cluster*.19); /* sand: paletteStone 반환값 저장 */
            wet=paletteStone(.25+cluster*.13);
        }
        sand=mix(wet,sand,smoothstep(.5,3.5,bank)); /* sand: 두 값을 보간한 결과 저장 */
        float pebbles=randomUnit(hashCell(ivec2(p/2.0)));
        if(pebbles>.93&&bank>1.0)sand=paletteStone(.42+pebbles*.15);
        color=mix(sand,color,smoothstep(shoreWidth-2.0,shoreWidth+1.5,bank)); /* 색상(color): 두 값을 보간한 결과 저장 */
    }
    /* 점유 칸 근처에서만 받침 흙을 계산합니다. 길·물·눈 자료는 그대로 두고 그 위에 그립니다. */
    if(bank>0.0&&uFootprintCount>0){
        bool near=false;
        ivec2 at=ivec2(floor(p/16.0)); /* at: 초기값으로 ivec2(floor(p/16.0)) 이용 */
        if(uFootprintCells!=0)near=footprintCells[at.y*uMapCells.x+at.x].x>0u;
        else for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)near=near||(terrainAt(at+ivec2(x,y))&256u)!=0u;
        if(near){ /* near 조건에 따라 분기함 */
            float wear=footprintWear(p);
            float dither=bayerValue(ivec2(p));
            wear=floor(wear*4.0+dither*.95)/4.0; /* wear: floor(wear*4.0+dither*.95)/4.0 저장 */
            vec3 dirt=paletteEarth(.30+cluster*.16+small*.06);
            if(randomUnit(hashCell(ivec2(p)))>.94)dirt=paletteEarth(.22);
            color=mix(color,dirt,wear*.92); /* 색상(color): 두 값을 보간한 결과 저장 */
        }
    }
    if(road<4.0&&bank>0.0){ /* road<4.0&&bank>0.0 조건에 따라 분기함 */
        /* 길 등급(field.w): 0 흙길, 1 자갈길, 1.4 돌길. 이웃 칸의 등급을 섞어 이음매를 부드럽게 둡니다. */
        vec3 dirtNormal,gravelNormal,flagNormal;
        vec3 dirt=dirtRoad(p,dirtNormal),gravel=gravelRoad(p,gravelNormal),flag=flagstoneRoad(p,flagNormal);
        float toGravel=smoothstep(.30,.70,field.w),toFlag=smoothstep(1.12,1.30,field.w); /* toGravel: 초기값으로 smoothstep 반환값 이용 */
        vec3 stone=mix(mix(dirt,gravel,toGravel),flag,toFlag);
        vec3 stoneNormal=normalize(mix(mix(dirtNormal,gravelNormal,toGravel),flagNormal,toFlag));
        float edge=road+(noiseValue(p/8.0)-.5)*2.0; /* edge: 초기값으로 road+(noiseValue(p/8.0)-.5)*2.0 이용 */
        float blend=1.0-smoothstep(-1.5,3.0,edge);
        color=mix(color,stone,blend);normal=normalize(mix(normal,stoneNormal,blend));
        if(blend>.5)material=5; /* blend>.5 조건에 따라 분기함 */
    }
    if((flags&32u)!=0u)color=mix(color,vec3(.80,.84,.79),.78);
    if(bank<0.0){ /* bank<0.0 조건에 따라 분기함 */
        material=7;float depth=-bank;
        vec4 wave=uWater!=0?texture(uWaves,p/uMap):vec4(0);
        float obstacle=1000.0; /* obstacle: 초기값으로 1000.0 이용 */
        for(int i=0;i<uGroundCasterCount;i++){
            Caster c=groundCasters[i];
            if(c.contactProfile.x<.5||c.contactProfile.z<=0.0||c.extent.z>14.0)continue; /* c.contactProfile.x<.5||c.contactProfile.z<=0.0||c.extent.z>14.0이면 이번 항목을 건너뜀 */
            if(distance(p,c.contact.xy)>36.0*c.contact.z)continue;
            obstacle=min(obstacle,contactDistance(c,p)); /* obstacle: obstacle·contactDistance(c,p) 중 작은 값 저장 */
        }
        depth=min(depth,max(0.0,obstacle));
        float body=.36+.36*exp(-depth/13.0)+wave.z*.14; /* body: 초기값으로 .36+.36*exp(-depth/13.0)+wave.z*.14 이용 */
        color=paletteWater(body);
        if((flags&8192u)!=0u)color=mix(color,vec3(.23,.40,.53),.42);
        normal=normalize(vec3(-wave.xy*smoothstep(0.0,10.0,depth),1)); /* 법선(normal): 단위 길이로 정규화한 벡터 저장 */
        float time=uWater!=0?uTime:0.0;
        vec2 flow=vec2(time*.31,-time*.17);
        vec2 stream=vec2(noiseValue(p/61.0+time*.013),noiseValue(p/137.0-time*.009))-.5; /* 스트림(stream): 초기값으로 vec2(noiseValue(p/61.0+time*.013),noiseValue(p/137.0-time*.009))-.5 이용 */
        vec2 distort=vec2(noiseValue(p/13.0+flow*.023),noiseValue(p/17.0-flow*.019))-.5;
        float net=cellularEdge(p/24.0+distort*.85+stream*.30+flow*.025);
        float caustic=(1.0-smoothstep(.027,.062,net))*exp(-depth/34.0)* /* caustic: 초기값으로 (1.0-smoothstep(.027,.062,net))*exp(-depth/34.0)* 이용 */
            step(.23,noiseValue(p/11.0+flow*.12));
        float foamLine=abs(depth-(1.3+sin(time*.83+noiseValue(p/19.0)*4.0)*.65));
        float broken=step(.33,noiseValue(p/7.0+flow*.13)); /* broken: 초기값으로 step 반환값 이용 */
        float foam=(1.0-smoothstep(.45,1.35,foamLine))*broken;
        color=mix(color,paletteWater(.94),max(foam*.73,caustic*.22)); /* 색상(color): 두 값을 보간한 결과 저장 */
    }
    outAlbedo=vec4(color,1);outNormalHeight=vec4(normal,0);
    outMaterial=vec4(float(material)/255.0,0,roughness,1);outOwner=vec4(0); /* 출력값 재질(outMaterial): vec4(float(material)/255.0,0,roughness,1);outOwner=vec4(0) 저장 */
}
