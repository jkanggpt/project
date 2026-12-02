in vec2 localUv,worldScreen,sourceUv,normalUv; /* in vec2 localUv,worldScreen,sourceUv,normalUv 셰이더 입력·출력 인터페이스를 선언함 */
flat in vec4 spriteTint,spriteShape,spriteSource,spriteNormalSource;
flat in uvec4 spriteTags;
in float bendSlope; /* in float bendSlope 셰이더 입력·출력 인터페이스를 선언함 */
uniform sampler2D uAlbedo,uNormals,uSurface,uWaves;
uniform vec2 uMap;
uniform float uTime,uDetail; /* uniform float uTime,uDetail 셰이더 입력·출력 인터페이스를 선언함 */
uniform int uWater,uNatural;
layout(location=0) out vec4 outAlbedo;
layout(location=1) out vec4 outNormalHeight; /* layout(location=1) out vec4 outNormalHeight 배치·바인딩·실행 그룹을 지정함 */
layout(location=2) out vec4 outMaterial;
layout(location=3) out vec4 outOwner;
float luminance(vec3 c){return dot(c,vec3(.299,.587,.114));} /* luminance: 벡터 내적 반환 */
/* 정확한 화소 경계에서 보간 오차로 바로 앞 열을 읽지 않도록 정수 좌표로 읽습니다. */
vec4 pointTexel(sampler2D image,vec2 uv){ /* pointTexel 함수의 처리 범위를 정의함 */
    ivec2 size=textureSize(image,0);
    ivec2 at=clamp(ivec2(floor(uv*vec2(size)+1e-4)),ivec2(0),size-1); /* at: 초기값으로 ivec2(floor(uv*vec2(size)+1e-4))의 ivec2(0)~size-1 범위 제한값 이용 */
    return texelFetch(image,at,0);
}
vec4 meadowColor(out vec3 bladeNormal) { /* meadowColor 함수의 처리 범위를 정의함 */
    float height=1.0-localUv.y;
    uint seed=spriteTags.w;
    int species=int(spriteShape.z+.5); /* 동물종(species): 초기값으로 int(spriteShape.z+.5) 이용 */
    int count=3+int(seed%5u);
    float cover=0.0,lit=0.0;
    for(int i=0;i<7;i++){ /* int i=0부터 i<7 동안 반복함 */
        if(i>=count)break;
        uint h=hashWord(seed+uint(i)*113u);
        float root=.12+randomUnit(h)*.76; /* 루트폴더(root): 초기값으로 .12+randomUnit(h)*.76 이용 */
        float tip=clamp(root+(randomUnit(h+1u)-.5)*.68,.05,.95);
        float tall=.48+randomUnit(h+2u)*.52;
        float along=height/tall; /* along: 초기값으로 height/tall 이용 */
        float center=mix(root,tip,along*along);
        float width=(species==3?.105:.073)*(1.0-along*.80);
        if(along<=1.0&&abs(localUv.x-center)<width){ /* along<=1.0&&abs(localUv.x-center)<width 조건에 따라 분기함 */
            cover=1.0;lit=randomUnit(h+3u)*.17+height*.13; /* cover: 1.0;lit=randomUnit(h+3u)*.17+height*.13 저장 */
        }
    }
    float tone=.28+spriteShape.w*.18+lit+height*.18; /* tone: 초기값으로 .28+spriteShape.w*.18+lit+height*.18 이용 */
    vec3 color=paletteGrass(tone);
    if(species==4)color=mix(color,paletteEarth(.55),.18);
    if(species==3){ /* species==3 조건에 따라 분기함 */
        float stem=abs(localUv.x-.50);
        bool leaf=length((localUv-vec2(.32,.42))/vec2(.22,.19))<1.0||
                  length((localUv-vec2(.65,.64))/vec2(.24,.17))<1.0; /* 벡터 길이를 계산함 */
        if(leaf||(stem<.065&&localUv.y>.40)){cover=1.0;color=paletteGrass(.39+height*.30+spriteShape.w*.10);}
    }
    if(species==3&&height>.70&&randomUnit(seed+87u)>.93){ /* species==3&&height>.70&&randomUnit(seed+87u)>.93 조건에 따라 분기함 */
        if(abs(localUv.x-.5)<.18){cover=1.0;color=vec3(.87,.82,.63);}
    }
    bladeNormal=normalize(vec3(-bendSlope,.22+.20*localUv.x,1)); /* blade 법선(bladeNormal): 단위 길이로 정규화한 벡터 저장 */
    return vec4(color,cover);
}
void main(){ /* main 함수의 처리 범위를 정의함 */
    uint kind=spriteTags.y;
    /* 공유 모서리의 화소 중심이 아틀라스의 옆 투명 칸을 읽지 않게 합니다. */
    vec2 size=vec2(textureSize(uAlbedo,0));
    vec2 lo=min(spriteSource.xy,spriteSource.xy+spriteSource.zw)+.5/size;
    vec2 hi=max(spriteSource.xy,spriteSource.xy+spriteSource.zw)-.5/size; /* hi: 초기값으로 max(spriteSource.xy,spriteSource.xy+spriteSource.zw)-.5/size 이용 */
    vec2 uv=clamp(sourceUv,lo,hi);
    vec3 tuftNormal=vec3(0,0,1);
    vec4 original=kind==8u&&uNatural!=0?meadowColor(tuftNormal):pointTexel(uAlbedo,uv); /* original: 초기값으로 kind==8u&&uNatural!=0?meadowColor(tuftNormal):pointTexel(uAlbedo,uv) 이용 */
    vec4 color=original*spriteTint;
    if((spriteTags.z&128u)!=0u){
        if(color.a<.005)discard; /* color.a<.005 조건에 따라 분기함 */
        outAlbedo=color;outNormalHeight=vec4(0);outMaterial=vec4(0);outOwner=vec4(0);return;
    }
    if(original.a<.5||color.a<.005)discard; /* original.a<.5||color.a<.005 조건에 따라 분기함 */
    if((spriteTags.z&8u)!=0u&&spriteTint.a<1.0){
        /* 사라지는 몸체의 법선이 밑의 지면 조명을 덮지 않도록 같은 화소에서 잘라냅니다. */
        if(spriteTint.a<=bayerValue(ivec2(floor(worldScreen))))discard;
        color.a=original.a; /* color의 a: original의 a 저장 */
    }
    float z=max(0.0,(1.0-localUv.y)*spriteShape.y);
    vec3 n=vec3(0,0,1); /* n: 초기값으로 vec3(0,0,1) 이용 */
    float emission=0.0,roughness=.75,occlusion=1.0;
    if((spriteTags.z&5u)!=0u){
        vec2 normalSize=vec2(textureSize(uNormals,0)); /* 법선 크기(normalSize): 초기값으로 vec2(textureSize(uNormals,0)) 이용 */
        vec2 normalLo=min(spriteNormalSource.xy,spriteNormalSource.xy+spriteNormalSource.zw)+.5/normalSize;
        vec2 normalHi=max(spriteNormalSource.xy,spriteNormalSource.xy+spriteNormalSource.zw)-.5/normalSize;
        vec2 at=clamp(normalUv,normalLo,normalHi); /* at: 초기값으로 normalUv의 normalLo~normalHi 범위 제한값 이용 */
        n=normalize(pointTexel(uNormals,at).rgb*2.0-1.0);
        if(spriteSource.z<0.0)n.x=-n.x;
        if((spriteTags.z&1u)!=0u){ /* (spriteTags.z&1u)!=0u 조건에 따라 분기함 */
            vec4 surface=pointTexel(uSurface,at);
            z=(surface.r*255.0+surface.g*255.0/256.0)*spriteShape.y;
            emission=surface.b; /* 발광량(emission): surface의 b 저장 */
        }else if((spriteTags.z&4u)!=0u){
            /* 구운 표면 RGBA: R 상대 높이, G 발광, B 거칠기, A 틈새 차폐입니다. */
            vec4 surface=pointTexel(uSurface,at);
            z=surface.r*spriteShape.y;
            emission=surface.g*clamp(spriteShape.w,0.0,1.0); /* 발광량(emission): surface.g*clamp(spriteShape.w,0.0,1.0) 저장 */
            roughness=surface.b;
            occlusion=surface.a; /* occlusion: surface의 a 저장 */
        }
    }else if(kind!=8u){
        float dx=luminance(pointTexel(uAlbedo,clamp(uv+vec2(1.0/size.x,0),lo,hi)).rgb)-luminance(pointTexel(uAlbedo,clamp(uv-vec2(1.0/size.x,0),lo,hi)).rgb); /* 가로차이(dx): 초기값으로 luminance 반환값 이용 */
        float dy=luminance(pointTexel(uAlbedo,clamp(uv+vec2(0,1.0/size.y),lo,hi)).rgb)-luminance(pointTexel(uAlbedo,clamp(uv-vec2(0,1.0/size.y),lo,hi)).rgb);
        if(spriteSource.z<0.0)dx=-dx;
        vec3 base=kind==1u?(localUv.y<.48?vec3(0,.42,.91):vec3(0,.95,.31)): /* 기준값(base): 초기값으로 kind==1u?(localUv.y<.48?vec3(0,.42,.91):vec3(0,.95,.31)): 이용 */
                  kind==2u?normalize(vec3((localUv.x-.5)*1.15,.45,.9)):
                  kind==3u?normalize(vec3((localUv.x-.5)*.9,.7,.7)):
                  kind==6u?normalize(vec3((localUv.x-.5),.35,.9)):vec3(0,0,1); /* if의 조건식에 kind==6u?normalize(vec3((localUv.x-.5),.35,.9)):vec3(0,0,1) 항목을 결합함 */
        n=normalize(base+vec3(-dx,-dy*.65,0)*uDetail*2.8);
    }
    if(kind==4u||kind==5u||kind==7u)z=0.0; /* kind==4u||kind==5u||kind==7u 조건에 따라 분기함 */
    if((spriteTags.z&8u)!=0u){
        /* 누운 원화의 앞면을 지면 쪽으로 돌린 뒤 화면 회전을 적용합니다. */
        n=normalize(vec3(n.x,-n.z,n.y));
        float c=cos(spriteShape.z),sn=sin(spriteShape.z);
        n.xy=mat2(c,sn,-sn,c)*n.xy; /* n의 xy: mat2(c,sn,-sn,c)*n.xy 저장 */
        n.z=max(n.z,.15);n=normalize(n);z=1.0;
    }
    if(kind==8u)n=uNatural!=0?tuftNormal:normalize(vec3(-bendSlope,.25,1)); /* kind==8u 조건에 따라 분기함 */
    if(uNatural!=0&&kind!=8u){
        float value=luminance(color.rgb);
        if(kind==2u&&color.g>color.r*1.06)color.rgb=mix(color.rgb,paletteGrass(value),.72); /* kind==2u&&color.g>color.r*1.06 조건에 따라 분기함 */
        if(kind==2u&&color.g<=color.r*1.06)color.rgb=mix(color.rgb,paletteWood(value),.60);
        if(kind==6u)color.rgb=mix(color.rgb,paletteStone(value),.72);
        if(kind==1u){ /* kind==1u 조건에 따라 분기함 */
            vec3 ramp=color.r>color.g*1.22?paletteRoof(value):
                      color.r>color.b*1.15&&value<.58?paletteWood(value):palettePlaster(value);
            color.rgb=mix(color.rgb,ramp,.55); /* color의 색상채널(rgb): 두 값을 보간한 결과 저장 */
        }
    }
    if(kind==7u&&uWater!=0){ /* kind==7u&&uWater!=0 조건에 따라 분기함 */
        vec4 wave=texture(uWaves,worldScreen/uMap);
        n=normalize(vec3(-wave.xy,1));z=0.0;
        float bands=floor((wave.z*.55+.5)*7.0)/7.0; /* bands: 초기값으로 floor((wave.z*.55+.5)*7.0)/7.0 이용 */
        color.rgb*=.93+bands*.14;
        float glint=step(.16,wave.z)*step(.3,wave.w);
        float shore=step(wave.w,.18)*step(.42,noiseValue(worldScreen*.18+vec2(uTime*.13,uTime*.031))); /* 물가(shore): 초기값으로 step 반환값 이용 */
        color.rgb+=vec3(.025,.035,.035)*glint+vec3(.04,.06,.055)*shore;
    }
    n=normalize(vec3(n.x+bendSlope*n.z,n.y,n.z)); /* n: 단위 길이로 정규화한 벡터 저장 */
    if(kind==4u){float macro=noiseValue(worldScreen*.017);color.rgb*=.94+macro*.11;}
    outAlbedo=vec4(color.rgb,color.a);
    outNormalHeight=vec4(n,z); /* 출력값 법선 높이(outNormalHeight): vec4(n,z) 저장 */
    outMaterial=vec4(float(kind)/255.0,emission,roughness,color.a*occlusion);
    uint owner=spriteTags.x;
    outOwner=vec4(float(owner&255u),float((owner>>8)&255u),float((owner>>16)&255u),float(owner>>24))/255.0; /* 출력값 owner(outOwner): vec4(float(owner&255u),float((owner>>8)&255u),float((owner>>16)&255u),flo… 저장 */
}
