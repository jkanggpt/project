in vec2 groundWorld;
uniform vec2 uMap;
uniform float uTime;
uniform int uWater;
uniform sampler2D uWaves;
layout(std430,binding=6) readonly buffer GroundCasters { Caster groundCasters[]; };
uniform int uGroundCasterCount;
struct Footprint { vec4 rect; vec4 settings; };
layout(std430,binding=7) readonly buffer Footprints { Footprint footprints[]; };
uniform int uFootprintCount;
uniform int uStaticGrass;
/* 멀리 본 화면(풀 묶음 인스턴스를 끈 상세 단계)의 정지한 풀 묶음입니다. 움직이는 풀과 같은 군집 잡음을
   쓰고 6×6 세계 화소 칸마다 뿌리 하나를 둡니다. 0은 풀 없음, 그 밖은 밝기 단계입니다. */
float staticTuft(vec2 p){
    ivec2 cell=ivec2(floor(p/6.0));
    for(int dy=0;dy<=1;dy++){
        ivec2 c=cell+ivec2(0,dy);
        uint seed=hashCell(c+ivec2(4099,-733));
        vec2 base=vec2(c)*6.0;
        float cluster=noiseValue((base+3.0)/47.0),gap=noiseValue((base+3.0)/21.0+vec2(13,9));
        float cover=smoothstep(.36,.65,cluster);
        if(randomUnit(seed)>mix(.03,.95,cover*cover)*(.42+gap*.66))continue;
        vec2 root=base+vec2(1.0+floor(randomUnit(seed+3u)*4.0),5.0);
        float height=3.0+floor(randomUnit(seed+5u)*4.0);
        float dx=p.x-root.x,rise=root.y-p.y;
        if(rise<0.0||rise>=height)continue;
        float lean=randomUnit(seed+7u)>.5?1.0:-1.0;
        for(int b=-1;b<=1;b++){
            float h=height-abs(float(b));
            float x=float(b)*(1.0+floor(rise/3.0))+(rise>=h-1.0?lean*0.0:0.0);
            if(abs(dx-x)<.5&&rise<h)return 1.0+rise/h;
        }
    }
    return 0.0;
}
/* 둥근 사각형까지의 부호 거리(안쪽 음수). */
float roundedBox(vec2 p,vec4 rect,float radius){
    vec2 extent=rect.zw*.5,center=rect.xy+extent;
    vec2 q=abs(p-center)-extent+radius;
    return length(max(q,vec2(0)))+min(max(q.x,q.y),0.0)-radius;
}
layout(std430,binding=5) readonly buffer FootprintCells { uvec4 footprintCells[]; };
uniform int uFootprintCells;
/* 받침 하나의 닳은 흙 정도입니다. */
float footprintAmount(int i,vec2 p,float jitter){
    Footprint f=footprints[i];
    if(p.x<f.rect.x-12.0||p.y<f.rect.y-12.0||p.x>f.rect.x+f.rect.z+12.0||p.y>f.rect.y+f.rect.w+12.0)return 0.0;
    bool plot=f.settings.w>.5;
    float d=roundedBox(p,f.rect,plot?2.0:min(5.0,min(f.rect.z,f.rect.w)*.4))+jitter*(plot?.6:1.0);
    float amount=1.0-smoothstep(plot?-1.0:-2.0,plot?2.5:3.5,d);
    if(!plot){
        /* 문 앞의 밟힌 자리는 더 짙고 길쭉합니다. */
        vec2 door=(p-f.settings.yz)/vec2(5.5,4.0);
        amount=max(amount,1.0-smoothstep(.55,1.25,length(door)+jitter*.08));
    }
    return amount*f.settings.x;
}
/* 실제 받침과 문 앞을 따라 닳은 흙. 잡음으로 테두리를 흩고 화소 디더로 끊어 각진 사각형을 피합니다.
   칸 목록이 있으면 그 칸에 닿는 받침(최대 셋)만 봅니다. */
float footprintWear(vec2 p){
    float wear=0.0;
    float jitter=(noiseValue(p/5.0)-.5)*3.0+(noiseValue(p/13.0+3.7)-.5)*4.5;
    if(uFootprintCells!=0){
        ivec2 cell=ivec2(floor(p/16.0));
        uvec4 entry=footprintCells[cell.y*uMapCells.x+cell.x];
        if(entry.x<=3u){
            if(entry.x>0u)wear=max(wear,footprintAmount(int(entry.y),p,jitter));
            if(entry.x>1u)wear=max(wear,footprintAmount(int(entry.z),p,jitter));
            if(entry.x>2u)wear=max(wear,footprintAmount(int(entry.w),p,jitter));
            return wear;
        }
    }
    for(int i=0;i<uFootprintCount;i++)wear=max(wear,footprintAmount(i,p,jitter));
    return wear;
}
layout(location=0) out vec4 outAlbedo;
layout(location=1) out vec4 outNormalHeight;
layout(location=2) out vec4 outMaterial;
layout(location=3) out vec4 outOwner;
/* 흙길: 다져진 흙의 큰 얼룩, 바퀴 자국처럼 어두운 띠, 작은 자갈·흙 알갱이. */
vec3 dirtRoad(vec2 p,out vec3 normal){
    float patchy=noiseValue(p/9.0),fine=noiseValue(p/2.3),streak=noiseValue(vec2(p.x/23.0,p.y/1.6));
    vec3 color=paletteEarth(.42+patchy*.16+fine*.06-step(.72,streak)*.07);
    normal=normalize(vec3((fine-.5)*.10,(patchy-.5)*.10,1));
    uint h=hashCell(ivec2(floor(p/2.0))+ivec2(311,-97));
    if(randomUnit(h)>.955){color=paletteStone(.40+randomUnit(h+1u)*.28);normal=normalize(vec3(-.25,-.30,1));}
    else if(randomUnit(h+7u)>.92)color=paletteEarth(.27+randomUnit(h+9u)*.06);
    return color;
}
/* 자갈길: 3화소 크기의 둥근 자갈 사이로 어두운 흙 틈이 보입니다. */
vec3 gravelRoad(vec2 p,out vec3 normal){
    vec2 grid=p/3.1;ivec2 cell=ivec2(floor(grid));
    float first=100.0,second=100.0;vec2 nearest=vec2(0);uint seed=0u;
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        ivec2 q=cell+ivec2(x,y);uint h=hashCell(q+ivec2(-1201,733));
        vec2 d=(vec2(q)+vec2(.15)+vec2(randomUnit(h),randomUnit(h+1u))*.70-grid)*3.1;
        float dist=dot(d,d);
        if(dist<first){second=first;first=dist;nearest=d;seed=h;}else second=min(second,dist);
    }
    float edge=(sqrt(second)-sqrt(first))*.5;
    float tone=randomUnit(seed+2u);
    vec3 color=tone<.55?paletteStone(.40+tone*.48):tone<.85?paletteEarth(.52+tone*.20):paletteStone(.74);
    if(edge<.38){color=paletteEarth(.24+noiseValue(p/5.0)*.08);normal=vec3(0,0,1);}
    else normal=normalize(vec3(-nearest*.22,1));
    return color;
}
/* 돌길: 흰 판석을 어긋나게 깔고 밝은 줄눈으로 나눕니다. */
vec3 flagstoneRoad(vec2 p,out vec3 normal){
    vec2 size=vec2(11.0,7.0);
    float row=floor(p.y/size.y);
    vec2 local=vec2(p.x+mod(row,2.0)*size.x*.5,p.y);
    ivec2 cell=ivec2(floor(local/size));
    uint h=hashCell(cell+ivec2(907,-55));
    vec2 inside=mod(local,size);
    float joint=min(min(inside.x,size.x-inside.x),min(inside.y,size.y-inside.y));
    float wear=noiseValue(p/17.0);
    vec3 color=palettePlaster(.62+randomUnit(h)*.22+wear*.08);
    if(randomUnit(hashCell(ivec2(p))+h)>.975)color=paletteStone(.62);
    normal=normalize(vec3((randomUnit(h+3u)-.5)*.10,(randomUnit(h+4u)-.5)*.10,1));
    if(joint<.9){color=paletteStone(.50+wear*.10);normal=vec3(0,0,1);}
    return color;
}
float cellularEdge(vec2 p) {
    ivec2 at=ivec2(floor(p));vec2 f=fract(p);float a=8,b=8;
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        ivec2 q=at+ivec2(x,y);uint h=hashCell(q);
        vec2 d=vec2(x,y)+vec2(randomUnit(h),randomUnit(h+9u))-f;
        float dist=length(d);
        if(dist<a){b=a;a=dist;}else b=min(b,dist);
    }
    return b-a;
}
void main(){
    vec2 p=floor(groundWorld)+.5;
    if(any(lessThan(p,vec2(0)))||any(greaterThanEqual(p,uMap)))discard;
    vec4 field=terrainField(p);float bank=field.x,road=field.y;
    uint flags=terrainAt(ivec2(floor(p/16.0)));
    float macro=noiseValue(p/67.0),cluster=noiseValue(p/19.0);
    float small=noiseValue(p/3.7);
    float level=.51+macro*.25+floor(cluster*4.0)*.035;
    vec3 color=paletteGrass(level),normal=vec3(0,0,1);
    /* 건물의 풀이 없는 영역도 본래 지면의 색·질감을 이어갑니다. */
    int material=4;
    /* 짧은 지피 식물도 칸별 그림 대신 월드 군집을 따릅니다. */
    uint dotSeed=hashCell(ivec2(floor(p/vec2(3,5))));
    vec2 blade=mod(p,vec2(3,5));
    if(noiseValue(p/37.0)>.60&&randomUnit(dotSeed)>.66&&blade.x<1.05&&blade.y<2.0+randomUnit(dotSeed+1u)*2.0)
        color=paletteGrass(level-.07);
    /* 멀리 볼 때의 정지 풀: 받침·길·물가 밖의 초지에만 둡니다. */
    if(uStaticGrass!=0&&(flags&1u)!=0u&&(flags&(16u|32u))==0u&&field.x>1.5&&field.y>2.5&&field.z>1.0){
        float tuft=staticTuft(p);
        if(tuft>0.0)color=paletteGrass(level-.12+(tuft-1.0)*.20);
    }
    if(field.z<3.0){
        vec3 rock=paletteStone(.35+small*.24+macro*.12);
        color=mix(rock,color,smoothstep(-2.0,3.0,field.z));
    }
    float wetGrass=step(.53,noiseValue(p/91.0+5.0));
    float shoreWidth=mix(7.0,3.0,wetGrass);
    if(bank<shoreWidth&&bank>=0.0){
        vec3 sand=paletteEarth(.50+cluster*.25);
        vec3 wet=paletteEarth(.26+cluster*.12);
        if(field.z<4.0||noiseValue(p/91.0+17.0)>.62){
            sand=paletteStone(.45+cluster*.19);
            wet=paletteStone(.25+cluster*.13);
        }
        sand=mix(wet,sand,smoothstep(.5,3.5,bank));
        float pebbles=randomUnit(hashCell(ivec2(p/2.0)));
        if(pebbles>.93&&bank>1.0)sand=paletteStone(.42+pebbles*.15);
        color=mix(sand,color,smoothstep(shoreWidth-2.0,shoreWidth+1.5,bank));
    }
    /* 점유 칸 근처에서만 받침 흙을 계산합니다. 길·물·눈 자료는 그대로 두고 그 위에 그립니다. */
    if(bank>0.0&&uFootprintCount>0){
        bool near=false;
        ivec2 at=ivec2(floor(p/16.0));
        if(uFootprintCells!=0)near=footprintCells[at.y*uMapCells.x+at.x].x>0u;
        else for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)near=near||(terrainAt(at+ivec2(x,y))&256u)!=0u;
        if(near){
            float wear=footprintWear(p);
            float dither=bayerValue(ivec2(p));
            wear=floor(wear*4.0+dither*.95)/4.0;
            vec3 dirt=paletteEarth(.30+cluster*.16+small*.06);
            if(randomUnit(hashCell(ivec2(p)))>.94)dirt=paletteEarth(.22);
            color=mix(color,dirt,wear*.92);
        }
    }
    if(road<4.0&&bank>0.0){
        /* 길 등급(field.w): 0 흙길, 1 자갈길, 1.4 돌길. 이웃 칸의 등급을 섞어 이음매를 부드럽게 둡니다. */
        vec3 dirtNormal,gravelNormal,flagNormal;
        vec3 dirt=dirtRoad(p,dirtNormal),gravel=gravelRoad(p,gravelNormal),flag=flagstoneRoad(p,flagNormal);
        float toGravel=smoothstep(.30,.70,field.w),toFlag=smoothstep(1.12,1.30,field.w);
        vec3 stone=mix(mix(dirt,gravel,toGravel),flag,toFlag);
        vec3 stoneNormal=normalize(mix(mix(dirtNormal,gravelNormal,toGravel),flagNormal,toFlag));
        float edge=road+(noiseValue(p/8.0)-.5)*2.0;
        float blend=1.0-smoothstep(-1.5,3.0,edge);
        color=mix(color,stone,blend);normal=normalize(mix(normal,stoneNormal,blend));
        if(blend>.5)material=5;
    }
    if((flags&32u)!=0u)color=mix(color,vec3(.80,.84,.79),.82);
    if(bank<0.0){
        material=7;float depth=-bank;
        vec4 wave=uWater!=0?texture(uWaves,p/uMap):vec4(0);
        float obstacle=1000.0;
        for(int i=0;i<uGroundCasterCount;i++){
            Caster c=groundCasters[i];
            if(c.contactProfile.x<.5||c.contactProfile.z<=0.0||c.extent.z>14.0)continue;
            if(distance(p,c.contact.xy)>36.0*c.contact.z)continue;
            obstacle=min(obstacle,contactDistance(c,p));
        }
        depth=min(depth,max(0.0,obstacle));
        float body=.36+.36*exp(-depth/13.0)+wave.z*.14;
        color=paletteWater(body);
        normal=normalize(vec3(-wave.xy*smoothstep(0.0,10.0,depth),1));
        float time=uWater!=0?uTime:0.0;
        vec2 flow=vec2(time*.31,-time*.17);
        vec2 stream=vec2(noiseValue(p/61.0+time*.013),noiseValue(p/137.0-time*.009))-.5;
        vec2 distort=vec2(noiseValue(p/13.0+flow*.023),noiseValue(p/17.0-flow*.019))-.5;
        float net=cellularEdge(p/24.0+distort*.85+stream*.30+flow*.025);
        float caustic=(1.0-smoothstep(.027,.062,net))*exp(-depth/34.0)*
            step(.23,noiseValue(p/11.0+flow*.12));
        float foamLine=abs(depth-(1.3+sin(time*.83+noiseValue(p/19.0)*4.0)*.65));
        float broken=step(.33,noiseValue(p/7.0+flow*.13));
        float foam=(1.0-smoothstep(.45,1.35,foamLine))*broken;
        color=mix(color,paletteWater(.94),max(foam*.73,caustic*.22));
    }
    outAlbedo=vec4(color,1);outNormalHeight=vec4(normal,0);
    outMaterial=vec4(float(material)/255.0,0,.75,1);outOwner=vec4(0);
}
