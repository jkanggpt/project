layout(local_size_x=8,local_size_y=8) in;
layout(rgba8,binding=0) writeonly uniform image2D outputImage;
uniform sampler2D uAlbedo,uNormalHeight,uMaterial,uOwner,uSunCache,uPointCache; /* uniform sampler2D uAlbedo,uNormalHeight,uMaterial,uOwner,uSunCache,uPointCache 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec2 uOrigin,uViewport,uMap;
uniform float uScale,uAmbient,uElevation;
uniform int uShadows,uView,uLightTileStride; /* uniform int uShadows,uView,uLightTileStride 셰이더 입력·출력 인터페이스를 선언함 */
uniform float uTime,uOvercast;
uniform int uWater,uLowDetail;
uniform vec3 uSunColor; /* uniform vec3 uSunColor 셰이더 입력·출력 인터페이스를 선언함 */
uniform float uSunIntensity;
layout(std430,binding=3) readonly buffer LightTiles {uint lightWords[];};
uint ownerAt(ivec2 p){uvec4 b=uvec4(round(texelFetch(uOwner,p,0)*255.0));return b.x|(b.y<<8)|(b.z<<16)|(b.w<<24);} /* ownerAt: 소유자 텍스처의 4채널을 32비트 식별자로 복원함 */
float visible(vec3 world,vec2 screen,int index,uint owner,float dither){ /* visible: 태양·점광원 캐시와 실제 차폐를 결합해 가시도를 구함 */
    if(uShadows==0)return 1.0;
    if(uLowDetail!=0){ /* uLowDetail!=0 조건에 따라 분기함 */
        /* 가장 멀리 본 상세 단계: 지면 그림자 캐시만 쓰고 화소별 차폐 반복을 생략합니다. */
        ivec2 at=ivec2(floor(world.xy));
        if(any(lessThan(at,ivec2(0)))||any(greaterThanEqual(at,ivec2(uMap))))return 1.0;
        if(index<0)return texelFetch(uSunCache,at,0).r; /* index<0 조건에 따라 분기함 */
        /* NVIDIA 컴파일러는 태양 호출(index=-1)을 펼친 뒤 닿지 않는 코드의 상수 첨자도 범위 오류로
           거부하므로, 배열·성분 첨자는 항상 0~3으로 묶어 둡니다. */
        int slot=clamp(index,0,3);
        if(index<4&&(lights[slot].tags.z&1u)==0u)return texelFetch(uPointCache,at,0)[slot];
        return 1.0; /* 1.0 반환 */
    }
    if(index>=0&&((lights[index].tags.z&1u)!=0u||index>=16))
        return localLightVisibility(world,screen,index,owner,dither); /* localLightVisibility 반환값 반환 */
    bool ground=owner==0u&&world.z<.01;
    if(!ground)return shadowVisibility(world,screen,index,2,owner,dither);
    float fixedVisibility=1.0; /* fixed 가시도(fixedVisibility): 초기값으로 1.0 이용 */
    ivec2 at=ivec2(floor(world.xy));
    if(all(greaterThanEqual(at,ivec2(0)))&&all(lessThan(at,ivec2(uMap)))){
        if(index<0)fixedVisibility=texelFetch(uSunCache,at,0).r; /* index<0 조건에 따라 분기함 */
        else if(index<4)fixedVisibility=texelFetch(uPointCache,at,0)[clamp(index,0,3)];
        else fixedVisibility=shadowVisibility(world,screen,index,0,0u,dither); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    }
    return min(fixedVisibility,shadowVisibility(world,screen,index,1,0u,dither)); /* fixedVisibility·shadowVisibility(world,screen,in… 중 작은 값 반환 */
}
void main(){ /* main 함수의 처리 범위를 정의함 */
    ivec2 pixel=ivec2(gl_GlobalInvocationID.xy); /* 화소(pixel): 초기값으로 ivec2(gl_GlobalInvocationID.xy) 이용 */
    if(any(greaterThanEqual(pixel,ivec2(uViewport))))return;
    vec4 albedo=texelFetch(uAlbedo,pixel,0);
    if(albedo.a<.05){imageStore(outputImage,pixel,vec4(.07,.09,.10,1));return;} /* albedo.a<.05 조건에 따라 분기함 */
    vec4 nh=texelFetch(uNormalHeight,pixel,0),material=texelFetch(uMaterial,pixel,0);
    vec3 normal=normalize(nh.xyz);
    int kind=int(round(material.r*255.0)); /* 종류(kind): 초기값으로 int(round(material.r*255.0)) 이용 */
    if(uView==1){imageStore(outputImage,pixel,vec4(albedo.rgb,1));return;}
    if(uView==2){imageStore(outputImage,pixel,vec4(normal*.5+.5,1));return;}
    if(uView==6){imageStore(outputImage,pixel,vec4(clamp(nh.w/48.0,0.0,1.0),material.g,material.z,1));return;} /* uView==6 조건에 따라 분기함 */
    if(kind==0){imageStore(outputImage,pixel,vec4(albedo.rgb,1));return;}
    vec2 screen=uOrigin+vec2(float(pixel.x)+.5,uViewport.y-float(pixel.y)-.5)/uScale;
    vec3 world=vec3(screen.x,screen.y+nh.w*.9,nh.w); /* 월드(world): 초기값으로 vec3(screen.x,screen.y+nh.w*.9,nh.w) 이용 */
    uint owner=ownerAt(pixel);
    float dither=bayerValue(ivec2(floor(screen)));
    float contact=uShadows!=0&&owner==0u&&uLowDetail==0?contactVisibility(world.xy,dither):1.0; /* 접점(contact): 초기값으로 uShadows!=0&&owner==0u&&uLowDetail==0?contactVisibility(world.xy,dither):… 이용 */
    /* 어두운 밤의 주변광은 푸른 달빛 색으로 바꿉니다. */
    float daylight=clamp((uAmbient-.065)/.435,0.0,1.0);
    vec3 skyColor=mix(vec3(.62,.72,1.08),vec3(.97,1,.97),daylight);
    vec3 radiance=skyColor*uAmbient*contact*clamp(material.w,.30,1.0); /* radiance: 초기값으로 skyColor*uAmbient*contact*clamp(material.w,.30,1.0) 이용 */
    float ndl=max(0.0,dot(normal,uSunDirection));ndl=floor(ndl*12.0+dither*.3)/12.0;
    float sunVisibility=1.0;
    if(uSunEnabled!=0){ /* uSunEnabled!=0 조건에 따라 분기함 */
        sunVisibility=ndl>0.0?visible(world,screen,-1,owner,dither):1.0;
        radiance+=uSunColor*uSunIntensity*ndl*sunVisibility; /* radiance: uSunColor*uSunIntensity*ndl*sunVisibility 더함 */
    }
    float specular=0.0,localVisibility=1.0;
    ivec2 tile=ivec2(floor((screen-uTileOrigin)/16.0)); /* 타일(tile): 초기값으로 ivec2(floor((screen-uTileOrigin)/16.0)) 이용 */
    bool tiled=all(greaterThanEqual(tile,ivec2(0)))&&all(lessThan(tile,uTileSize));
    int lightOffset=tiled?(tile.y*uTileSize.x+tile.x)*uLightTileStride:0;
    bool listed=tiled&&lightWords[lightOffset+1]==0u; /* listed: 초기값으로 tiled&&lightWords[lightOffset+1]==0u 이용 */
    int lightCount=listed?int(lightWords[lightOffset]):uLightCount;
    vec3 localRadiance=vec3(0);
    for(int item=0;item<lightCount;item++){ /* int item=0부터 item<lightCount 동안 반복함 */
        int k=listed?int(lightWords[lightOffset+2+item]):item;
        Light light=lights[k];vec3 direction=light.position.xyz-world;float range=length(direction);
        if(range>=light.position.w)continue; /* range>=light.position.w이면 이번 항목을 건너뜀 */
        float visibility=visible(world,screen,k,owner,dither);
        localVisibility=min(localVisibility,visibility);
        direction/=max(.01,range); /* 방향(direction): .01·range 중 큰 값 나눔 */
        float diffuse=max(0.0,dot(normal,direction));diffuse=floor(diffuse*12.0+dither*.3)/12.0;
        float attenuation=pow(1.0-range/light.position.w,2.0)*light.color.w*visibility;
        localRadiance+=light.color.rgb*diffuse*attenuation; /* localRadiance: light.color.rgb*diffuse*attenuation 더함 */
        vec3 halfway=normalize(direction+vec3(0,.70710678,.70710678));
        float roughness=clamp(material.z,.10,1.0);
        float power=mix(76.0,12.0,roughness); /* power: 초기값으로 두 값을 보간한 결과 이용 */
        specular+=floor(pow(max(0.0,dot(normal,halfway)),power)*4.0)/4.0*(.012+(1.0-roughness)*.065)*attenuation;
    }
    /* 군중의 등불이 겹쳐도 하얗게 타지 않도록 지역광 합에 부드러운 무릎을 둡니다. */
    float peak=max(localRadiance.r,max(localRadiance.g,localRadiance.b));
    radiance+=localRadiance/(1.0+max(0.0,peak-.95)*.55);
    if(uView==7){ /* uView==7 조건에 따라 분기함 */
        float load=float(lightCount)/24.0;
        imageStore(outputImage,pixel,vec4(clamp(vec3(load,load*.55,listed?.15:.9),0.0,1.0),1));
        return; /* 현재 함수 처리를 끝냄 */
    }
    float lampStrength=clamp((.55-uAmbient)/.4,0.0,1.0);
    vec3 emissionHue=albedo.rgb/max(.08,max(albedo.r,max(albedo.g,albedo.b))); /* 발광량 hue(emissionHue): 초기값으로 albedo.rgb/max(.08,max(albedo.r,max(albedo.g,albedo.b))) 이용 */
    vec3 emission=emissionHue*material.g*(material.g>.8?.40:.28)*lampStrength;
    vec3 color=albedo.rgb*sqrt(clamp(radiance,vec3(.012),vec3(1.75)))+specular*vec3(1,.9,.7)+emission;
    vec3 sunReflection=vec3(0); /* sunReflection: 초기값으로 vec3(0) 이용 */
    if(kind==7&&uSunEnabled!=0){
        /* 고정 시점·햇빛 방향·물결 법선으로 반짝임을 계산합니다. 미세면은 세계 화소 칸(3×1)에 고정되어
           타일 경계와 화면 이동에 따라 움직이지 않고, 물결 효과가 꺼지면 시간도 멈춥니다. */
        vec3 viewDirection=vec3(0,.70710678,.70710678);
        vec3 halfway=normalize(uSunDirection+viewDirection);
        ivec2 facetCell=ivec2(floor(screen/vec2(3.0,1.0))); /* facet 칸(facetCell): 초기값으로 ivec2(floor(screen/vec2(3.0,1.0))) 이용 */
        uint facetSeed=hashCell(facetCell+ivec2(9157,-311));
        float clock=uWater!=0?uTime:0.0;
        float phase=floor(clock*(3.0+randomUnit(facetSeed)*4.0)+randomUnit(facetSeed+7u)*8.0); /* 단계(phase): 초기값으로 정수 방향으로 내린 값 이용 */
        uint twinkle=hashWord(facetSeed^uint(int(phase))*0x27d4eb2du);
        vec2 jitter=vec2(randomUnit(twinkle),randomUnit(twinkle+19u))*2.0-1.0;
        vec2 slope=normal.xy/max(.2,normal.z)*6.0+jitter*.42; /* slope: 초기값으로 normal.xy/max(.2,normal.z)*6.0+jitter*.42 이용 */
        vec3 facet=normalize(vec3(slope,1.0));
        float aligned=dot(facet,halfway);
        float glint=smoothstep(.955,.985,aligned); /* glint: 초기값으로 smoothstep 반환값 이용 */
        /* 큰 물결 마루를 따라 짧고 흐린 가로 띠를 더합니다. */
        float crest=noiseValue(vec2(screen.x/9.0+clock*.11,screen.y/1.7-clock*.04));
        float streak=step(.70,crest)*smoothstep(.80,.95,dot(normalize(vec3(normal.xy*6.0,1.0)),halfway))*.45;
        float elevation=smoothstep(4.0,18.0,uElevation); /* elevation: 초기값으로 smoothstep 반환값 이용 */
        float strength=elevation*(1.0-.9*clamp(uOvercast,0.0,1.0))*sunVisibility;
        float level=floor(clamp(max(glint,streak)*strength,0.0,1.0)*4.0+dither*.35)/4.0;
        vec3 sunColor=uSunColor/max(.05,max(uSunColor.r,max(uSunColor.g,uSunColor.b)))*.96; /* sun 색상(sunColor): 초기값으로 uSunColor/max(.05,max(uSunColor.r,max(uSunColor.g,uSunColor.b)))*.96 이용 */
        sunReflection=sunColor*level*.38*clamp(uSunIntensity,0.0,1.0);
        color+=sunReflection; /* 색상(color): sunReflection 더함 */
    }
    if(uView==5)color=sunReflection;
    if(uView==3)color=vec3(sunVisibility); /* uView==3 조건에 따라 분기함 */
    if(uView==4)color=vec3(localVisibility);
    imageStore(outputImage,pixel,vec4(clamp(color,0.0,1.0),1)); /* 계산한 값을 출력 이미지 화소에 저장함 */
}
