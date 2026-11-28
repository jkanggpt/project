/* 시야 경계 구름(층 잡음 지도).
   - 미탐험 칸(시야 0)과 그 둘레에 그린 여유 지면 한 칸은 바닥 구름층이 항상 불투명하게 덮습니다.
   - 탐험했지만 지금 보이지 않는 칸(시야 1)은 옅은 안개만 덮어 기억한 땅이 보입니다.
   - 바닥층은 세계 좌표에 고정된 왜곡 다중 옥타브 잡음이고, 위의 두 층은 다른 크기·바람으로 흐르며
     카메라 중심 기준 시차로 움직입니다. 위층은 가림만 더하므로 숨은 내용이 드러나지 않습니다. */
layout(local_size_x=8,local_size_y=8) in;
layout(std430,binding=3) readonly buffer FogVisibility { uint fogVisibility[]; };
layout(rgba8,binding=0) writeonly uniform image2D outputImage;
uniform ivec2 uMapCells;
uniform vec2 uViewport,uOrigin;
uniform float uScale,uTime,uAmbient,uElevation;
uniform int uSunEnabled,uBlock;

uint fogState(ivec2 cell){
    if(any(lessThan(cell,ivec2(0)))||any(greaterThanEqual(cell,uMapCells)))return 0u;
    return min(fogVisibility[cell.y*uMapCells.x+cell.x],2u);
}
/* 가장 가까운 미탐험 칸까지의 거리(화소). 미탐험 칸 안은 0, 두 칸 넘게 떨어지면 40입니다. */
float hiddenDistance(vec2 world){
    ivec2 cell=ivec2(floor(world/16.0));
    if(fogState(cell)==0u)return 0.0;
    /* 세 칸(48화소) 안의 미탐험 칸만 찾으면 가장자리 계산에 충분합니다. */
    float nearest=48.0;
    for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++){
        ivec2 q=cell+ivec2(x,y);
        if(fogState(q)!=0u)continue;
        vec2 low=vec2(q)*16.0,high=low+16.0;
        nearest=min(nearest,length(max(max(low-world,world-high),vec2(0))));
    }
    return nearest;
}
/* 지금 보이지 않는 칸의 비율을 3차 B-스플라인으로 부드럽게 섞습니다(안개 세기). */
float memoryBlend(vec2 world){
    vec2 p=world/16.0-.5;
    ivec2 cell=ivec2(floor(p));
    vec2 f=fract(p),one=1.0-f;
    vec4 wx=vec4(one.x*one.x*one.x,3.0*f.x*f.x*f.x-6.0*f.x*f.x+4.0,-3.0*f.x*f.x*f.x+3.0*f.x*f.x+3.0*f.x+1.0,f.x*f.x*f.x)/6.0;
    vec4 wy=vec4(one.y*one.y*one.y,3.0*f.y*f.y*f.y-6.0*f.y*f.y+4.0,-3.0*f.y*f.y*f.y+3.0*f.y*f.y+3.0*f.y+1.0,f.y*f.y*f.y)/6.0;
    float hidden=0.0;
    for(int y=0;y<4;y++)for(int x=0;x<4;x++)
        if(fogState(cell+ivec2(x-1,y-1))<2u)hidden+=wx[x]*wy[y];
    return hidden;
}
/* 격자 방향 줄무늬가 없는 기울기(펄린) 잡음과 옥타브마다 회전한 다중 옥타브 합입니다. */
vec2 gradientAt(ivec2 c){
    float angle=float(hashCell(c)&1023u)*(6.2831853/1024.0);
    return vec2(cos(angle),sin(angle));
}
float perlin(vec2 p){
    ivec2 i=ivec2(floor(p));vec2 f=fract(p);
    vec2 u=f*f*f*(f*(f*6.0-15.0)+10.0);
    float a=dot(gradientAt(i),f),b=dot(gradientAt(i+ivec2(1,0)),f-vec2(1,0));
    float c=dot(gradientAt(i+ivec2(0,1)),f-vec2(0,1)),d=dot(gradientAt(i+ivec2(1,1)),f-vec2(1,1));
    return mix(mix(a,b,u.x),mix(c,d,u.x),u.y)*.72+.5;
}
float fbm(vec2 p,int octaves){
    const mat2 turn=mat2(.80,-.60,.60,.80);
    float sum=0.0,amplitude=.5,total=0.0;
    for(int i=0;i<6;i++){
        if(i>=octaves)break;
        sum+=amplitude*perlin(p);total+=amplitude;
        p=turn*p*2.02+vec2(17.13,-9.31);amplitude*=.52;
    }
    return sum/total;
}
/* 한 구름층: 바람에 흐르는 좌표를 부드럽게 휜 뒤 높이(밀도)를 만듭니다. */
vec2 layerCoord(vec2 q,float scale,vec2 drift,float t,float salt){
    vec2 warp=vec2(fbm(q/(scale*2.4)+vec2(salt,t*.0019),2),fbm(q/(scale*2.2)+vec2(t*.0015,salt+5.2),2))-.5;
    return (q+warp*scale*.55+drift*t)/scale+vec2(salt*1.7,salt*.3);
}
float heightAt(vec2 r,int octaves){return clamp((fbm(r,octaves)-.38)*2.3,0.0,1.0);}
/* 큰 덩이의 기울기로 왼쪽 위 햇빛 명암을, 골짜기의 낮은 높이로 그늘을 만듭니다. */
void layerSample(vec2 q,float scale,vec2 drift,float t,int octaves,float salt,out float density,out float light){
    vec2 r=layerCoord(q,scale,drift,t,salt);
    density=heightAt(r,octaves);
    float delta=.045;
    float h0=heightAt(r,3),hx=heightAt(r+vec2(delta,0),3),hy=heightAt(r+vec2(0,delta),3);
    vec3 normal=normalize(vec3(-(hx-h0)/delta,-(hy-h0)/delta,1.6));
    float diffuse=clamp(dot(normal,normalize(vec3(-.55,-.62,.56))),0.0,1.0);
    float grain=(perlin(q/5.5+vec2(salt,0))-.5)*.08;
    light=clamp(diffuse*.62+smoothstep(.05,.85,h0)*.38+grain,0.0,1.0);
}
/* 시차: 카메라 중심을 기준으로 높은 층일수록 화면을 더 빨리 지나갑니다. */
vec2 parallax(vec2 world,vec2 center,float k){return center+(world-center)/(1.0+k);}
void shade(float density,float lit,out vec3 color,float day,float warm,float dither,float depth){
    float tone=clamp(lit*.92+density*.10+depth,0.0,1.0);
    tone=floor(tone*6.0+dither*.85)/6.0;
    vec3 shadowDay=vec3(.64,.66,.73),lightDay=vec3(.97,.96,.92);
    vec3 shadowNight=vec3(.12,.13,.20),lightNight=vec3(.31,.32,.43);
    vec3 shadowWarm=vec3(.48,.42,.55),lightWarm=vec3(.99,.79,.66);
    vec3 lowColor=mix(mix(shadowNight,shadowDay,day),shadowWarm,warm*day);
    vec3 highColor=mix(mix(lightNight,lightDay,day),lightWarm,warm*day);
    color=mix(lowColor,highColor,tone);
}
void main(){
    ivec2 block=ivec2(gl_GlobalInvocationID.xy);
    ivec2 first=block*uBlock;
    ivec2 size=imageSize(outputImage);
    if(any(greaterThanEqual(first,size)))return;
    vec2 world=floor(uOrigin+vec2(float(first.x)+.5,uViewport.y-float(first.y)-.5)/max(uScale,.001))+.5;
    float distance=hiddenDistance(world);
    float memory=memoryBlend(world);
    vec4 result=vec4(0);
    vec3 cover=vec3(.5);
    if(distance<47.0||memory>0.0){
        float t=uTime;
        int octaves=uBlock>1?3:5;
        vec2 center=uOrigin+uViewport*.5/max(uScale,.001);
        vec2 toLight=vec2(-.60,-.80);
        float dither=bayerValue(ivec2(world));
        float day=clamp((uAmbient-.065)/.435,0.0,1.0);
        float warm=uSunEnabled!=0?1.0-smoothstep(12.0,26.0,uElevation):0.0;
        /* 바닥층(세계 고정) */
        float base,baseLit;
        layerSample(world,160.0,vec2(.16,-.05),t,octaves,0.0,base,baseLit);
        /* 위층 두 개(시차·다른 바람) */
        vec2 middleAt=parallax(world,center,.22),topAt=parallax(world,center,.48);
        float middle,middleLit,shadowDensity,unused;
        layerSample(middleAt,112.0,vec2(.42,-.11),t,octaves,11.0,middle,middleLit);
        layerSample(middleAt-toLight*12.0,112.0,vec2(.42,-.11),t,3,11.0,shadowDensity,unused);
        float middleCover=smoothstep(.30,.62,middle);
        float middleShadow=smoothstep(.30,.62,shadowDensity);
        float top=0.0,topLit=.7;
        if(uBlock==1)layerSample(topAt,70.0,vec2(.71,-.24),t,4,23.0,top,topLit);
        float topCover=smoothstep(.50,.78,top)*.50;
        vec3 baseColor,middleColor,topColor;
        shade(base,baseLit,baseColor,day,warm,dither,-.10-middleShadow*.16);
        shade(middle,middleLit,middleColor,day,warm,dither,.06);
        shade(top,topLit,topColor,day,warm,dither,.12);
        vec3 color=mix(baseColor,middleColor,middleCover*.9);
        color=mix(color,topColor,topCover);
        /* 바닥층은 미탐험 칸을 완전히 덮고, 보이는 칸 안쪽 가장자리에서만 덩이 모양으로 풀립니다. */
        /* 독립된 다중 옥타브 잡음으로 가장자리를 1~29화소 들쭉날쭉하게 밀어 칸 경계의 직선을 숨깁니다. */
        float bay=fbm(world/36.0+vec2(t*.004,4.0),4);
        float intrusion=1.0+28.0*smoothstep(.32,.74,bay);
        float width=3.0+9.0*perlin(world/17.0+vec2(t*.005,0));
        float alpha=distance<=0.0?1.0:1.0-smoothstep(intrusion,intrusion+width,distance);
        /* 위층 구름 자락은 가장자리 근처에서 땅 위로 반투명하게 흘러 들어옵니다. */
        float edge=1.0-smoothstep(0.0,30.0,distance);
        alpha=max(alpha,max(middleCover*.55,topCover*.8)*edge);
        /* 기억한 땅(시야 1)은 옅은 안개만 둡니다. */
        float haze=memory*(.26+.16*base);
        alpha=max(alpha,haze);
        alpha=floor(alpha*6.0+dither*.95)/6.0;
        if(distance<=0.0)alpha=1.0;
        cover=color;
        color*=mix(.86,1.0,alpha);
        result=alpha>0.0?vec4(color,alpha):vec4(0);
    }
    /* 묶음 계산에서도 미탐험 칸에 속한 화소는 화소마다 확인해 항상 불투명하게 씁니다. */
    for(int y=0;y<uBlock;y++)for(int x=0;x<uBlock;x++){
        ivec2 pixel=first+ivec2(x,y);
        if(any(greaterThanEqual(pixel,size)))continue;
        vec2 at=floor(uOrigin+vec2(float(pixel.x)+.5,uViewport.y-float(pixel.y)-.5)/max(uScale,.001))+.5;
        vec4 value=fogState(ivec2(floor(at/16.0)))==0u?vec4(cover,1):result;
        imageStore(outputImage,pixel,value);
    }
}
