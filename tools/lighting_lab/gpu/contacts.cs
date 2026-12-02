/* 원화 알파의 아래 윤곽만 지면에 쓰며 상체를 종이처럼 눕히지 않습니다. */
layout(local_size_x=64) in;
layout(std430,binding=0) buffer Fronts { vec2 fronts[]; };
layout(r8,binding=0) writeonly uniform image2D contactImage; /* layout(r8,binding=0) writeonly uniform image2D contactImage 배치·바인딩·실행 그룹을 지정함 */
layout(rgba16f,binding=1) writeonly uniform image2D frontImage;
uniform sampler2D uSourceTexture,uContactPolicy;
uniform vec4 uSource; /* uniform vec4 uSource 셰이더 입력·출력 인터페이스를 선언함 */
uniform ivec2 uPage;
uniform int uPass,uKind;
vec4 policy(){return texelFetch(uContactPolicy,ivec2(clamp(uKind,0,7),0),0)*255.0;} /* policy: texelFetch(uContactPolicy,ivec2(clamp(uKind,0,7),0),0)*255.0 반환 */
bool supported(vec2 span){return span.x<1000.0&&(uKind!=3||span.x>=fronts[256].x-2.0);} /* supported: span.x<1000.0&&(uKind!=3||span.x>=fronts[256].x-2.0) 반환 */
void main(){ /* main 함수의 처리 범위를 정의함 */
    uint id=gl_GlobalInvocationID.x; /* 식별자(id): 초기값으로 gl_GlobalInvocationID의 가로좌표(x) 이용 */
    vec4 rules=policy();
    if(uPass==0){
        if(id>=256u)return; /* id>=256u이면 현재 처리를 종료함 */
        float x=(float(id)+.5)*.5-64.0;
        float front=1024.0;
        if(abs(x)<32.0){ /* abs(x)<32.0 조건에 따라 분기함 */
            ivec2 size=textureSize(uSourceTexture,0);
            ivec2 origin=ivec2(floor(uSource.xy*vec2(size)+.5));
            int height=max(1,int(abs(uSource.w)*float(size.y)+.5)); /* 높이(height): 초기값으로 1·int(abs(uSource.w)*float(size.y)… 중 큰 값 이용 */
            int width=max(1,int(abs(uSource.z)*float(size.x)+.5));
            int sourceX=origin.x+int(floor((x/64.0+.5)*float(width)));
            float strip=clamp(rules.r/255.0,.04,.6); /* strip: 초기값으로 rules.r/255.0의 .04~.6 범위 제한값 이용 */
            for(int y=height-1;y>=int(float(height)*(1.0-strip));y--){
                /* 정수 원화 화소를 읽어 드라이버의 정규화 좌표 반올림에 영향을 받지 않습니다. */
                ivec2 at=clamp(ivec2(sourceX,origin.y+y),ivec2(0),size-1);
                if(texelFetch(uSourceTexture,at,0).a>=.5){
                    front=(float(y+1)-float(height))*64.0/float(width); /* front: (float(y+1)-float(height))*64.0/float(width) 저장 */
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        fronts[id]=vec2(front,front-rules.g);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if(uPass==1){
        if(id!=0u)return; /* id!=0u이면 현재 처리를 종료함 */
        float lowest=-1024.0;
        for(int x=0;x<256;x++)if(fronts[x].x<1000.0)lowest=max(lowest,fronts[x].x);
        fronts[256]=vec2(lowest);return; /* fronts[256]: vec2(lowest);return 저장 */
    }
    if(id>=256u*128u)return;
    ivec2 at=ivec2(int(id)%256,int(id)/256); /* at: 초기값으로 ivec2(int(id)%256,int(id)/256) 이용 */
    if(at.y==0){
        float nearest=1024.0;int closest=257;
        for(int x=0;x<256;x++)if(supported(fronts[x])&&abs(x-at.x)<closest){ /* int x=0부터 x<256 동안 반복함 */
            closest=abs(x-at.x);nearest=fronts[x].x;
        }
        imageStore(frontImage,ivec2(at.x,uPage.y/128*16+uPage.x/256), /* 계산한 값을 출력 이미지 화소에 저장함 */
            vec4(nearest,fronts[at.x].x,supported(fronts[at.x])?1.0:0.0,closest<257?1.0:0.0));
    }
    vec2 p=(vec2(at)+.5)*.5-vec2(64,48); /* p: 초기값으로 (vec2(at)+.5)*.5-vec2(64,48) 이용 */
    float best=4.0;bool inside=false;
    vec2 own=fronts[at.x];
    if(supported(own))inside=p.y<=own.x&&p.y>=own.y; /* supported(own) 조건에 따라 분기함 */
    for(int dx=-8;dx<=8;dx++){
        int x=at.x+dx;
        if(x<0||x>=256)continue; /* x<0||x>=256이면 이번 항목을 건너뜀 */
        vec2 span=fronts[x];
        if(!supported(span))continue;
        float outside=max(max(span.y-p.y,p.y-span.x),0.0); /* outside: 초기값으로 max(span.y-p.y,p.y-span.x)·0.0 중 큰 값 이용 */
        float distance=length(vec2(max(abs(float(dx))*.5-.25,0.0),outside));
        if(inside){
            distance=abs(float(dx))*.5+min(abs(p.y-span.x),abs(p.y-span.y)); /* 거리(distance): 정수 절댓값 저장 */
            if(x>0&&!supported(fronts[x-1]))distance=min(distance,abs(float(dx))*.5+.25);
            if(x<255&&!supported(fronts[x+1]))distance=min(distance,abs(float(dx))*.5+.25); /* x<255&&!supported(fronts[x+1]) 조건에 따라 분기함 */
        }
        best=min(best,distance); /* 최선값(best): best·distance 중 작은 값 저장 */
    }
    float signedDistance=inside?-max(.125,best):max(.125,best);
    imageStore(contactImage,uPage+at,vec4(clamp(.5+signedDistance/8.0,0.0,1.0),0,0,1)); /* 계산한 값을 출력 이미지 화소에 저장함 */
}
