/* 시야 경계 구름과 비·눈(층 잡음 지도).
   - 미탐험 칸(시야 0)과 그 둘레에 그린 여유 지면 한 칸은 바닥 구름층이 항상 불투명하게 덮습니다.
     가림 범위는 세계 좌표에 고정하고, 바닥층 무늬만 약한 시차로 움직여 땅에 붙어 보이지 않게 합니다.
   - 탐험했지만 지금 보이지 않는 칸(시야 1)은 옅은 안개만 덮어 기억한 땅이 보입니다.
   - 위의 두 층은 크기·바람이 다르고 더 큰 시차로 흐르며, 보이는 땅 위에서도 반투명하게 이어집니다.
     위층은 가림만 더하므로 숨은 내용이 드러나지 않습니다.
   - 무늬는 시작할 때 한 번 만든 이음매 없는 잡음 지도(uCloudNoise)를 서로 다른 크기로 겹쳐 읽습니다.
   - 비·눈은 깊이가 다른 층의 반투명 빗줄기·눈송이를 화면 화소에 그리고 구름 위에 합칩니다. */
layout(local_size_x=8,local_size_y=8) in;
layout(std430,binding=3) readonly buffer FogVisibility { uint fogVisibility[]; };
layout(rgba8,binding=0) writeonly uniform image2D outputImage; /* layout(rgba8,binding=0) writeonly uniform image2D outputImage 배치·바인딩·실행 그룹을 지정함 */
uniform ivec2 uMapCells;
uniform vec2 uViewport,uOrigin;
uniform float uScale,uTime,uAmbient,uWarm; /* uniform float uScale,uTime,uAmbient,uWarm 셰이더 입력·출력 인터페이스를 선언함 */
uniform int uSunEnabled,uBlock;
uniform sampler2D uCloudNoise;
uniform vec2 uSeedOffset; /* uniform vec2 uSeedOffset 셰이더 입력·출력 인터페이스를 선언함 */
uniform float uRain,uSnow;

uint fogState(ivec2 cell){ /* fogState 함수의 처리 범위를 정의함 */
    if(any(lessThan(cell,ivec2(0)))||any(greaterThanEqual(cell,uMapCells)))return 0u; /* any(lessThan(cell,ivec2(0)))||any(greaterThanEqual(cell,uMapCells)) 조건에 따라 분기함 */
    return min(fogVisibility[cell.y*uMapCells.x+cell.x],2u);
}
/* 가장 가까운 미탐험 칸까지의 거리(화소). 미탐험 칸 안은 0, 두 칸 넘게 떨어지면 40입니다. */
float hiddenDistance(vec2 world){ /* hiddenDistance 함수의 처리 범위를 정의함 */
    ivec2 cell=ivec2(floor(world/16.0));
    if(fogState(cell)==0u)return 0.0; /* fogState(cell)==0u 조건에 따라 분기함 */
    /* 세 칸(48화소) 안의 미탐험 칸만 찾으면 가장자리 계산에 충분합니다. */
    float nearest=48.0;
    for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++){
        ivec2 q=cell+ivec2(x,y); /* q: 초기값으로 cell+ivec2(x,y) 이용 */
        if(fogState(q)!=0u)continue;
        vec2 low=vec2(q)*16.0,high=low+16.0;
        nearest=min(nearest,length(max(max(low-world,world-high),vec2(0)))); /* 최근접대상(nearest): nearest·length(max(max(low-world,world-h… 중 작은 값 저장 */
    }
    return nearest; /* 최근접대상(nearest) 반환 */
}
/* 지금 보이지 않는 칸의 비율을 3차 B-스플라인으로 부드럽게 섞습니다(안개 세기). */
float memoryBlend(vec2 world){ /* memoryBlend 함수의 처리 범위를 정의함 */
    vec2 p=world/16.0-.5;
    ivec2 cell=ivec2(floor(p)); /* 칸(cell): 초기값으로 ivec2(floor(p)) 이용 */
    vec2 f=fract(p),one=1.0-f;
    vec4 wx=vec4(one.x*one.x*one.x,3.0*f.x*f.x*f.x-6.0*f.x*f.x+4.0,-3.0*f.x*f.x*f.x+3.0*f.x*f.x+3.0*f.x+1.0,f.x*f.x*f.x)/6.0;
    vec4 wy=vec4(one.y*one.y*one.y,3.0*f.y*f.y*f.y-6.0*f.y*f.y+4.0,-3.0*f.y*f.y*f.y+3.0*f.y*f.y+3.0*f.y+1.0,f.y*f.y*f.y)/6.0; /* wy: 초기값으로 vec4(one.y*one.y*one.y,3.0*f.y*f.y*f.y-6.0*f.y*f.y+4.0,-3.0*f.y*f.y*f.y+3… 이용 */
    float hidden=0.0;
    for(int y=0;y<4;y++)for(int x=0;x<4;x++)
        if(fogState(cell+ivec2(x-1,y-1))<2u)hidden+=wx[x]*wy[y]; /* fogState(cell+ivec2(x-1,y-1))<2u 조건에 따라 분기함 */
    return hidden;
}
/* 한 구름층: 넓은 휘는 장으로 좌표를 흔든 뒤 세 크기의 잡음을 겹칩니다. 큰 덩이의 기울기로
   왼쪽 위 햇빛, 덩이 높이로 골짜기 그늘을 칠합니다. */
float layerSample(vec2 q,float scale,vec2 drift,float t,float salt,out float light){ /* layerSample 함수의 처리 범위를 정의함 */
    /* 잡음 지도 한 장에 큰 덩이가 네 개 들어 있으므로 층 크기(scale)가 덩이 크기가 되도록 네 배로 늘립니다. */
    vec2 base=q/(scale*4.0)+uSeedOffset+vec2(salt*.37,salt*.61);
    vec4 warp=texture(uCloudNoise,base*.43+vec2(t*.0009,-t*.0006));
    vec2 r=base+(warp.ab-.5)*.13+drift*(t/(scale*4.0)); /* r: 초기값으로 base+(warp.ab-.5)*.13+drift*(t/(scale*4.0)) 이용 */
    float n1=texture(uCloudNoise,r).r,n2=texture(uCloudNoise,r*2.31+vec2(.37,.11)).g,
          n3=texture(uCloudNoise,r*5.13+vec2(.71,.29)).b;
    float density=clamp((n1*.62+n2*.28+n3*.10-.40)*2.8,0.0,1.0); /* 밀도(density): 초기값으로 (n1*.62+n2*.28+n3*.10-.40)*2.8의 0.0~1.0 범위 제한값 이용 */
    float e=.009;
    float hx=texture(uCloudNoise,r+vec2(e,0)).r,hy=texture(uCloudNoise,r+vec2(0,e)).r;
    vec3 normal=normalize(vec3(-(hx-n1)/e*.20,-(hy-n1)/e*.20,1.0)); /* 법선(normal): 초기값으로 단위 길이로 정규화한 벡터 이용 */
    float diffuse=clamp(dot(normal,normalize(vec3(-.55,-.62,.56))),0.0,1.0);
    light=clamp(diffuse*.60+smoothstep(.05,.85,density)*.34+(n3-.5)*.12,0.0,1.0);
    return density; /* 밀도(density) 반환 */
}
/* 시차: 카메라 중심을 기준으로 높은 층일수록 화면을 더 빨리 지나갑니다. */
vec2 parallax(vec2 world,vec2 center,float k){return center+(world-center)/(1.0+k);} /* parallax: center+(world-center)/(1.0+k) 반환 */
void shade(float density,float lit,out vec3 color,float day,float warm,float dither,float depth){ /* shade 함수의 처리 범위를 정의함 */
    float tone=clamp(lit*.92+density*.10+depth,0.0,1.0); /* tone: 초기값으로 lit*.92+density*.10+depth의 0.0~1.0 범위 제한값 이용 */
    tone=floor(tone*6.0+dither*.85)/6.0;
    vec3 shadowDay=vec3(.64,.66,.73),lightDay=vec3(.97,.96,.92);
    vec3 shadowNight=vec3(.12,.13,.20),lightNight=vec3(.31,.32,.43); /* 그림자 night(shadowNight): 초기값으로 vec3(.12,.13,.20),lightNight=vec3(.31,.32,.43) 이용 */
    vec3 shadowWarm=vec3(.48,.42,.55),lightWarm=vec3(.99,.79,.66);
    vec3 lowColor=mix(mix(shadowNight,shadowDay,day),shadowWarm,warm*day);
    vec3 highColor=mix(mix(lightNight,lightDay,day),lightWarm,warm*day); /* 상한 색상(highColor): 초기값으로 두 값을 보간한 결과 이용 */
    color=mix(lowColor,highColor,tone);
}
/* 빗줄기 한 층: 비스듬한 격자 칸마다 하나의 짧은 반투명 줄기가 아래로 떨어집니다. */
float rainLayer(vec2 pixel,vec2 shift,vec2 cell,float speed,float slant,float density,float t,uint salt){ /* rainLayer 함수의 처리 범위를 정의함 */
    vec2 p=pixel+shift;
    p.x-=p.y*slant; /* p의 가로좌표(x): p.y*slant 뺌 */
    p.y-=t*speed;
    ivec2 index=ivec2(floor(p/cell));
    uint h=hashWord(uint(index.x)*0x9e3779b9u^uint(index.y)*0x85ebca6bu^salt^uWorldSeed); /* 높이(h): 초기값으로 hashWord 반환값 이용 */
    if(randomUnit(h)>density)return 0.0;
    vec2 local=p-vec2(index)*cell;
    float column=floor(randomUnit(h+1u)*(cell.x-1.0)); /* 열(column): 초기값으로 정수 방향으로 내린 값 이용 */
    float span=cell.y*(.30+randomUnit(h+2u)*.45);
    float start=randomUnit(h+3u)*(cell.y-span);
    if(abs(local.x-column-.5)>.5||local.y<start||local.y>start+span)return 0.0; /* abs(local.x-column-.5)>.5||local.y<start||local.y>start+span 조건에 따라 분기함 */
    return .45+.55*(local.y-start)/span;
}
float snowLayer(vec2 pixel,vec2 shift,float cell,float speed,float size,float density,float t,uint salt){ /* snowLayer 함수의 처리 범위를 정의함 */
    vec2 p=pixel+shift;
    p.y-=t*speed;
    ivec2 index=ivec2(floor(p/cell)); /* 인덱스(index): 초기값으로 ivec2(floor(p/cell)) 이용 */
    uint h=hashWord(uint(index.x)*0x9e3779b9u^uint(index.y)*0x85ebca6bu^salt^uWorldSeed);
    if(randomUnit(h)>density)return 0.0;
    vec2 local=p-vec2(index)*cell; /* local: 초기값으로 p-vec2(index)*cell 이용 */
    vec2 flake=vec2(1.0+randomUnit(h+1u)*(cell-3.0),1.0+randomUnit(h+2u)*(cell-3.0));
    flake.x+=sin(t*(1.1+randomUnit(h+3u))+randomUnit(h+4u)*6.28)*2.0;
    return all(lessThan(abs(local-flake),vec2(size*.5)))?1.0:0.0; /* all(lessThan(abs(local-flake),vec2(size*.5)))?1.0:0.0 반환 */
}
void main(){ /* main 함수의 처리 범위를 정의함 */
    ivec2 block=ivec2(gl_GlobalInvocationID.xy); /* block: 초기값으로 ivec2(gl_GlobalInvocationID.xy) 이용 */
    ivec2 first=block*uBlock;
    ivec2 size=imageSize(outputImage);
    if(any(greaterThanEqual(first,size)))return; /* any(greaterThanEqual(first,size))이면 현재 처리를 종료함 */
    vec2 world=floor(uOrigin+vec2(float(first.x)+.5,uViewport.y-float(first.y)-.5)/max(uScale,.001))+.5;
    float distance=hiddenDistance(world);
    float memory=memoryBlend(world); /* 메모리(memory): 초기값으로 memoryBlend 반환값 이용 */
    float t=uTime;
    vec2 center=uOrigin+uViewport*.5/max(uScale,.001);
    vec2 toLight=vec2(-.60,-.80); /* to 광원(toLight): 초기값으로 vec2(-.60,-.80) 이용 */
    float dither=bayerValue(ivec2(world));
    float day=clamp((uAmbient-.065)/.435,0.0,1.0);
    float warm=uWarm; /* warm: 초기값으로 uWarm 이용 */
    /* 바닥층: 가림은 세계에 고정하고 무늬만 약한 시차로 움직입니다. */
    float baseLit,base=layerSample(parallax(world,center,.07),170.0,vec2(.16,-.05),t,0.0,baseLit);
    /* 위층 두 개(더 큰 시차·다른 바람) */
    vec2 middleAt=parallax(world,center,.24),topAt=parallax(world,center,.50);
    float middleLit,unused;
    float middle=layerSample(middleAt,118.0,vec2(.42,-.11),t,11.0,middleLit); /* middle: 초기값으로 layerSample 반환값 이용 */
    float middleShadow=smoothstep(.36,.66,layerSample(middleAt-toLight*12.0,118.0,vec2(.42,-.11),t,11.0,unused));
    float topLit=.7,top=uBlock>1?0.0:layerSample(topAt,72.0,vec2(.71,-.24),t,23.0,topLit);
    vec3 baseColor,middleColor,topColor; /* 기준값 색상(baseColor)·middle 색상(middleColor)·상단 색상(topColor) 저장 공간을 선언함 */
    shade(base,baseLit,baseColor,day,warm,dither,-.10-middleShadow*.16);
    shade(middle,middleLit,middleColor,day,warm,dither,.06);
    shade(top,topLit,topColor,day,warm,dither,.12); /* shade 함수를 호출함 */
    float middleCover=smoothstep(.36,.66,middle),topCover=smoothstep(.50,.78,top)*.50;
    /* 바닥층 가장자리: 독립된 다중 옥타브 잡음으로 1~29화소 들쭉날쭉하게 밀려 들어옵니다. */
    float bay=texture(uCloudNoise,world/560.0+uSeedOffset+vec2(t*.0004,.3)).g;
    float intrusion=1.0+28.0*smoothstep(.40,.62,bay);
    float width=3.0+9.0*texture(uCloudNoise,world/300.0+vec2(.5,t*.0005)).b; /* 너비(width): 초기값으로 3.0+9.0*texture(uCloudNoise,world/300.0+vec2(.5,t*.0005)).b 이용 */
    float baseAlpha=distance<=0.0?1.0:1.0-smoothstep(intrusion,intrusion+width,distance);
    /* 탐험했지만 지금 보이지 않는 땅의 안개: 52~84%로 기억한 땅은 비치되 미탐험(불투명)과 구별됩니다. */
    float haze=memory*(.52+.32*base);
    bool remembered=haze>baseAlpha;
    baseAlpha=max(baseAlpha,haze); /* 기준값 투명도(baseAlpha): baseAlpha·haze 중 큰 값 저장 */
    /* 위층은 경계 안팎 모두에서 이어집니다. 보이는 땅 위에서는 두꺼운 덩이만 반투명하게 지나갑니다. */
    float overLand=1.0-baseAlpha;
    float upperAlpha=max(middleCover*mix(.30,.90,1.0-overLand)*smoothstep(.42,.70,middle),topCover*mix(.55,1.0,1.0-overLand));
    vec3 color=baseColor; /* 색상(color): 초기값으로 기준값 색상(baseColor) 이용 */
    float alpha=baseAlpha;
    /* 위층을 바닥층(또는 땅) 위에 덮어 칠합니다. */
    vec3 upperColor=mix(middleColor,topColor,topCover>middleCover*.9?.7:.0);
    float combined=upperAlpha+alpha*(1.0-upperAlpha);
    color=combined>0.0?(upperColor*upperAlpha+color*alpha*(1.0-upperAlpha))/combined:color; /* 색상(color): combined>0.0?(upperColor*upperAlpha+color*alpha*(1.0-upperAlpha))/combine… 저장 */
    alpha=combined;
    alpha=floor(alpha*6.0+dither*.95)/6.0;
    /* 안개 위로 두꺼운 위층 구름이 지나가도 기억한 땅은 완전히 가리지 않습니다. */
    if(remembered)alpha=min(alpha,5.0/6.0);
    if(distance<=0.0)alpha=1.0;
    vec3 cover=color; /* cover: 초기값으로 색상(color) 이용 */
    color*=mix(.86,1.0,alpha);
    vec4 result=alpha>0.0?vec4(color,alpha):vec4(0);
    /* 비·눈: 깊이가 다른 세 층(먼 층은 작고 느리고 옅음)과 바닥의 짧은 물튀김, 전체를 살짝 흐리게 합니다. */
    vec4 weather=vec4(0);
    /* 비·눈 무늬는 위에서 아래로 내려가는 화면 좌표(y 아래쪽 증가)로 만듭니다. 출력 영상은 아래 줄이 0이라
       그대로 쓰면 빗줄기가 위로 올라가고 시차도 카메라와 반대로 움직였습니다. */
    vec2 screenPixel=vec2(float(first.x),uViewport.y-float(first.y));
    if(uRain>.01){
        vec2 pixel=screenPixel; /* 화소(pixel): 초기값으로 화면 화소(screenPixel) 이용 */
        float drops=max(rainLayer(pixel,center*.15,vec2(5,22),150.0,.16,.42*uRain,t,0x1u)*.24,
                    max(rainLayer(pixel,center*.35,vec2(7,30),230.0,.18,.36*uRain,t,0x2u)*.34,
                        rainLayer(pixel,center*.70,vec2(11,44),330.0,.20,.28*uRain,t,0x3u)*.46)); /* rainLayer 함수를 호출함 */
        ivec2 splashCell=ivec2(floor(world/vec2(11,9)));
        uint sh=hashCell(splashCell+ivec2(77,-31));
        float phase=fract(t*1.6+randomUnit(sh)); /* 단계(phase): 초기값으로 fract 반환값 이용 */
        vec2 splashAt=vec2(splashCell)*vec2(11,9)+vec2(2.0+randomUnit(sh+1u)*7.0,2.0+randomUnit(sh+2u)*5.0);
        float splash=(phase<.14&&abs(world.y-splashAt.y)<.6&&abs(world.x-splashAt.x)<1.0+phase*8.0&&alpha<.5)?.32*uRain:0.0;
        float drop=max(drops,splash); /* drop: 초기값으로 drops·splash 중 큰 값 이용 */
        vec3 rainColor=mix(vec3(.55,.62,.72),vec3(.80,.86,.92),day);
        float veil=.10*uRain;
        weather=vec4(mix(vec3(.30,.34,.40),rainColor,drop>0.0?1.0:0.0),max(drop,veil)); /* 날씨(weather): vec4(mix(vec3(.30,.34,.40),rainColor,drop>0.0?1.0:0.0),max(drop,veil)) 저장 */
    }else if(uSnow>.01){
        vec2 pixel=screenPixel;
        float flakes=max(snowLayer(pixel,center*.20,9.0,18.0,1.0,.40*uSnow,t,0x4u)*.65, /* flakes: 초기값으로 max(snowLayer(pixel,center*.20,9.0,18.0,1.0,.40*uSnow,t,0x4u)*.65 이용 */
                         snowLayer(pixel,center*.55,14.0,32.0,2.0,.30*uSnow,t,0x5u)*.90);
        weather=vec4(mix(vec3(.70,.74,.80),vec3(.96,.97,1.0),day*.6+.4),max(flakes,.05*uSnow)); /* 날씨(weather): vec4(mix(vec3(.70,.74,.80),vec3(.96,.97,1.0),day*.6+.4),max(flakes,.05*uS… 저장 */
    }
    if(weather.a>0.0){
        float a=weather.a+result.a*(1.0-weather.a); /* a: 초기값으로 weather.a+result.a*(1.0-weather.a) 이용 */
        vec3 c=(weather.rgb*weather.a+result.rgb*result.a*(1.0-weather.a))/max(a,1e-4);
        result=vec4(c,a); /* 결과(result): vec4(c,a) 저장 */
    }
    vec4 hiddenResult=vec4(mix(cover,weather.rgb,weather.a),1);
    /* 묶음 계산에서도 미탐험 칸에 속한 화소는 화소마다 확인해 항상 불투명하게 씁니다. */
    for(int y=0;y<uBlock;y++)for(int x=0;x<uBlock;x++){
        ivec2 pixel=first+ivec2(x,y);
        if(any(greaterThanEqual(pixel,size)))continue; /* any(greaterThanEqual(pixel,size))이면 이번 항목을 건너뜀 */
        vec2 at=floor(uOrigin+vec2(float(pixel.x)+.5,uViewport.y-float(pixel.y)-.5)/max(uScale,.001))+.5;
        imageStore(outputImage,pixel,fogState(ivec2(floor(at/16.0)))==0u?hiddenResult:result); /* 계산한 값을 출력 이미지 화소에 저장함 */
    }
}
