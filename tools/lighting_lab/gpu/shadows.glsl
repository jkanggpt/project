layout(std430,binding=0) readonly buffer Casters {Caster casters[];};
layout(std430,binding=1) readonly buffer Lights {Light lights[];};
layout(std430,binding=2) buffer Tiles {uint tileWords[];}; /* layout(std430,binding=2) buffer Tiles 배치·바인딩·실행 그룹을 지정함 */
layout(std430,binding=4) buffer StaticTiles {uint staticWords[];};
uniform int uCasterCount,uLightCount,uSunEnabled;
uniform vec3 uSunDirection; /* uniform vec3 uSunDirection 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec2 uTileOrigin;
uniform ivec2 uTileSize;
uniform sampler2D uShadowWind; /* uniform sampler2D uShadowWind 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec2 uShadowMap;
uniform float uShadowTime;
uniform int uShadowFoliage; /* uniform int uShadowFoliage 셰이더 입력·출력 인터페이스를 선언함 */
bool slabInterval(float p,float d,float lo,float hi,inout float first,inout float last){ /* slabInterval 함수의 처리 범위를 정의함 */
    if(abs(d)<1e-8)return p>=lo&&p<=hi;
    float a=(lo-p)/d,b=(hi-p)/d; /* a: 초기값으로 (lo-p)/d,b=(hi-p)/d 이용 */
    first=max(first,min(a,b));last=min(last,max(a,b));return first<=last;
}
float clippedRoundedCover(Caster c,vec3 p,vec3 d,float dither){ /* clippedRoundedCover 함수의 처리 범위를 정의함 */
    vec3 q=(p-c.center.xyz)/c.extent.xyz,v=d/c.extent.xyz;
    float a=dot(v,v);
    if(a<1e-12)return casterCover(c,p,d,dither); /* a<1e-12 조건에 따라 분기함 */
    float center=-dot(q,v)/a,closest=clamp(center,.0001,.9999);
    if(length(q+v*closest)>1.42)return 0.0;
    float originalCoverage=roundedCoverAt(c,q,v,closest,dither); /* original 덮임정도(originalCoverage): 초기값으로 roundedCoverAt 반환값 이용 */
    if(originalCoverage<=0.0)return 0.0;
    float signX=c.contactProfile.y>.5?-1.0:1.0;
    float x=128.0+2.0*signX*(p.x-c.contact.x)/c.contact.z; /* 가로좌표(x): 초기값으로 128.0+2.0*signX*(p.x-c.contact.x)/c.contact.z 이용 */
    float dx=2.0*signX*d.x/c.contact.z;
    int column=int(floor(x+dx*closest));
    if(p.y+d.y*closest<=contactFrontAt(c,column))return originalCoverage; /* p.y+d.y*closest<=contactFrontAt(c,column) 조건에 따라 분기함 */
    vec3 nearest=q+v*center;
    float square=2.0164-dot(nearest,nearest);
    if(square<0.0)return 0.0; /* square<0.0 조건에 따라 분기함 */
    float halfSpan=sqrt(square/a);
    float first=max(.0001,center-halfSpan),last=min(.9999,center+halfSpan);
    if(first>last||!slabInterval(x,dx,0.0,256.0,first,last))return 0.0; /* first>last||!slabInterval(x,dx,0.0,256.0,first,last) 조건에 따라 분기함 */
    float startX=x+dx*first;
    int direction=dx<0.0?-1:1;
    column=clamp(dx<0.0?int(ceil(startX))-1:int(floor(startX)),0,255); /* 열(column): dx<0.0?int(ceil(startX))-1:int(floor(st…의 0~255 범위 제한값 저장 */
    float covered=0.0;
    /* 원화의 아래 윤곽을 세운 절단면으로 둥근 체적의 앞쪽만 잘라 냅니다. */
    for(int step=0;step<256;step++){
        if(column<0||column>255)break;
        float end=last; /* 끝점(end): 초기값으로 마지막값(last) 이용 */
        if(abs(dx)>1e-8)end=min(end,(float(column+(direction>0?1:0))-x)/dx);
        float low=first,high=end,front=contactFrontAt(c,column);
        if(d.y>1e-8)high=min(high,(front-p.y)/d.y); /* d.y>1e-8 조건에 따라 분기함 */
        else if(d.y< -1e-8)low=max(low,(front-p.y)/d.y);
        else if(p.y>front)high=low-1.0;
        if(low<=high){ /* low<=high 조건에 따라 분기함 */
            covered=max(covered,roundedCoverAt(c,q,v,clamp(center,low,high),dither));
            if(covered>=originalCoverage)return originalCoverage; /* covered>=originalCoverage 조건에 따라 분기함 */
        }
        if(end>=last||abs(dx)<1e-8)break;
        first=max(first,end);column+=direction; /* 첫값(first): max(first,end);column+=direction 저장 */
    }
    return min(covered,originalCoverage); /* covered·originalCoverage 중 작은 값 반환 */
}
float upperCover(Caster c,vec3 p,vec3 d,float dither){ /* upperCover 함수의 처리 범위를 정의함 */
    return c.tags.z==1u?clippedRoundedCover(c,p,d,dither):casterCover(c,p,d,dither); /* c.tags.z==1u?clippedRoundedCover(c,p,d,dither):casterCover(c,p,d,dither) 반환 */
}
float groundedCover(Caster c,vec3 p,vec3 d,float dither){ /* groundedCover 함수의 처리 범위를 정의함 */
    if(c.contactProfile.x<.5)return casterCover(c,p,d,dither); /* c.contactProfile.x<.5 조건에 따라 분기함 */
    float first=.00001,last=.99999,height=c.contactProfile.z;
    bool inSlab=height>0.0&&slabInterval(p.z,d.z,0.0,height,first,last)&&
        slabInterval(p.x,d.x,c.contact.x-32.0*c.contact.z,c.contact.x+32.0*c.contact.z,first,last)&& /* slabInterval 함수를 호출함 */
        slabInterval(p.y,d.y,c.contact.y-48.0*c.contact.w,c.contact.y+1.0,first,last);
    if(inSlab){
        float span=length(d.xy)*(last-first); /* span: 초기값으로 벡터 길이 이용 */
        int count=clamp(int(ceil(span/max(.20,min(.5,c.contact.z*.25)))),1,512);
        for(int i=0;i<=512;i++){
            if(i>count)break; /* i>count이면 반복을 끝냄 */
            vec2 at=p.xy+d.xy*mix(first,last,float(i)/float(count));
            if(contactDistance(c,at)<=0.0)return c.extent.w; /* contactDistance(c,at)<=0.0 조건에 따라 분기함 */
        }
    }
    /* 근사 상체는 정확한 하단 층 아래에서 다시 그림자를 만들지 않습니다. */
    if(d.z>0.0){
        float start=clamp((height-p.z)/d.z,0.0,1.0);
        if(start>=1.0)return 0.0; /* start>=1.0 조건에 따라 분기함 */
        return upperCover(c,p+d*start,d*(1.0-start),dither);
    }
    if(p.z<height)return 0.0; /* p.z<height 조건에 따라 분기함 */
    float end=d.z<0.0?clamp((height-p.z)/d.z,0.0,1.0):1.0;
    return upperCover(c,p,d*end,dither); /* upperCover 반환값 반환 */
}
const int TILE_LIMIT=128;
const int TILE_STRIDE=130; /* 타일 stride(TILE_STRIDE): 초기값으로 130 이용 */
int tileOffset(vec2 screenWorld){ /* tileOffset 함수의 처리 범위를 정의함 */
    ivec2 tile=ivec2(floor((screenWorld-uTileOrigin)/16.0));
    if(any(lessThan(tile,ivec2(0)))||any(greaterThanEqual(tile,uTileSize)))return -1; /* any(lessThan(tile,ivec2(0)))||any(greaterThanEqual(tile,uTileSize)) 조건에 따라 분기함 */
    return (tile.y*uTileSize.x+tile.x)*TILE_STRIDE;
}
float shadowVisibility(vec3 p,vec2 screenWorld,int lightIndex,int mode,uint receiver,float dither){ /* shadowVisibility: 광원에서 수신점까지의 차폐를 합산함 */
    /* 지면에서는 반그림자 띠의 디더를 화소별 잡음으로 바꿔 가장자리가 직선 대신 풀잎처럼 끊기게 합니다.
       수신 위치는 움직이지 않으므로 받침 앞의 정확한 절단선을 넘지 않습니다. */
    if(receiver==0u&&p.z<.01)
        dither=fract(dither+randomUnit(hashCell(ivec2(floor(p.xy))+ivec2(-517,211))));
    int offset=tileOffset(screenWorld); /* 오프셋(offset): 초기값으로 tileOffset 반환값 이용 */
    bool fallback=offset<0;
    if(!fallback)fallback=tileWords[offset+1]!=0u;
    int count=fallback?uCasterCount:int(tileWords[offset]); /* 개수(count): 초기값으로 fallback?uCasterCount:int(tileWords[offset]) 이용 */
    /* 태양(-1)으로 펼쳐진 호출에서도 상수 첨자가 범위를 벗어나지 않게 0 이상으로 묶습니다. */
    int slot=max(lightIndex,0);
    vec3 ray=lightIndex<0?uSunDirection*8192.0:lights[slot].position.xyz-p;
    uint source=lightIndex<0?0u:lights[slot].tags.x; /* 원본(source): 초기값으로 lightIndex<0?0u:lights[slot].tags.x 이용 */
    uint interior=lightIndex<0?0u:lights[slot].tags.y;
    float covered=0.0;
    for(int i=0;i<count;i++){ /* int i=0부터 i<count 동안 반복함 */
        uint index=fallback?uint(i):tileWords[offset+2+i];
        Caster c=casters[index];
        if(c.tags.x==receiver||c.tags.x==source||(interior!=0u&&c.tags.x==interior))continue; /* c.tags.x==receiver||c.tags.x==source||(interior!=0u&&c.tags.x==interior)이면 이번 항목을 건너뜀 */
        if(mode==0&&c.tags.y!=0u)continue;
        if(mode==1&&c.tags.y==0u)continue;
        if(uShadowFoliage!=0&&(c.tags.w&2u)!=0u){ /* uShadowFoliage!=0&&(c.tags.w&2u)!=0u 조건에 따라 분기함 */
            float wind=texture(uShadowWind,c.contact.xy/uShadowMap).x;
            c.center.x+=floor(foliageBend(wind,c.tags.x*7919u,uShadowTime)*c.extent.x*.04+.5); /* c.center.x: 정수 방향으로 내린 값 더함 */
        }
        covered=max(covered,groundedCover(c,p,ray,dither)); /* covered: covered·groundedCover(c,p,ray,dither) 중 큰 값 저장 */
    }
    return 1.0-covered; /* 1.0-covered 반환 */
}
float contactVisibility(vec2 p,float dither){ /* contactVisibility: 지면 접점의 주변 차폐 정도를 구함 */
    int offset=tileOffset(p); /* 오프셋(offset): 초기값으로 tileOffset 반환값 이용 */
    bool fallback=offset<0;
    if(!fallback)fallback=tileWords[offset+1]!=0u;
    int count=fallback?uCasterCount:int(tileWords[offset]); /* 개수(count): 초기값으로 fallback?uCasterCount:int(tileWords[offset]) 이용 */
    float covered=0.0;
    for(int i=0;i<count;i++){
        Caster c=casters[fallback?uint(i):tileWords[offset+2+i]]; /* c: 초기값으로 casters[fallback?uint(i):tileWords[offset+2+i]] 이용 */
        if((c.tags.w&1u)==0u)continue;
        float coverage;
        if(c.contactProfile.x>.5){ /* c.contactProfile.x>.5 조건에 따라 분기함 */
            float distance=contactDistance(c,p);
            coverage=distance>=3.99*min(c.contact.z,c.contact.w)?0.0:
                (1.0-smoothstep(0.0,2.5,distance))*.24; /* float distance의 초기값·계산식을 이어 구성함 */
        }else if(c.tags.z==0u){
            /* 받침 접촉 음영: 각진 사각형 대신 둥근 상자와 잡음으로 흩은 좁은 띠입니다. */
            float radius=min(c.extent.x,c.extent.y)*.6;
            vec2 q=abs(p-c.center.xy)-c.extent.xy+radius;
            float edge=length(max(q,vec2(0)))+min(max(q.x,q.y),0.0)-radius; /* edge: 초기값으로 length(max(q,vec2(0)))+min(max(q.x,q.y),0.0)-radius 이용 */
            edge+=(noiseValue(p/4.0)-.5)*2.4;
            coverage=clamp(1.0-edge/3.0,0.0,1.0)*.18;
        }else{ /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            float distance=length((p-c.contact.xy)/max(c.contact.zw,vec2(.1)));
            coverage=clamp((1.22-distance)/.65,0.0,1.0)*.27; /* 덮임정도(coverage): clamp((1.22-distance)/.65,0.0,1.0)*.27 저장 */
        }
        covered=max(covered,floor(coverage*20.0+dither*.5)/20.0); /* covered: covered·floor(coverage*20.0+dither*.5)/2… 중 큰 값 저장 */
    }
    return 1.0-covered; /* 1.0-covered 반환 */
}

/* 이동하는 작은 등불은 지면 거리장 대신 가까운 고정 체적을 검사합니다. */
float localLightVisibility(vec3 p,vec2 screenWorld,int lightIndex,uint receiver,float dither){ /* localLightVisibility: 근거리 광원과 수신점 사이의 차폐를 구함 */
    int offset=tileOffset(screenWorld);
    bool fallback=offset<0; /* fallback: 초기값으로 offset<0 이용 */
    if(!fallback)fallback=staticWords[offset+1]!=0u;
    int count=fallback?uCasterCount:int(staticWords[offset]);
    Light light=lights[lightIndex]; /* 광원(light): 초기값으로 lights[lightIndex] 이용 */
    vec3 ray=light.position.xyz-p;
    float covered=0.0;
    for(int i=0;i<count;i++){ /* int i=0부터 i<count 동안 반복함 */
        Caster c=casters[fallback?uint(i):staticWords[offset+2+i]];
        if(c.tags.y!=0u||c.tags.x==receiver||c.tags.x==light.tags.x||c.tags.x==light.tags.y)continue;
        if(distance(c.center.xy,p.xy)>light.position.w+length(c.extent.xy))continue; /* distance(c.center.xy,p.xy)>light.position.w+length(c.extent.xy)이면 이번 항목을 건너뜀 */
        covered=max(covered,casterCover(c,p,ray,dither));
    }
    return 1.0-covered; /* 1.0-covered 반환 */
}
