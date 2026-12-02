in vec2 puffUv;
in vec3 puffWorld;
layout(std430,binding=1) readonly buffer Lights {Light lights[];}; /* layout(std430,binding=1) readonly buffer Lights 배치·바인딩·실행 그룹을 지정함 */
layout(std430,binding=3) readonly buffer LightTiles {uint lightWords[];};
uniform int uLightCount,uLightTileStride,uSunEnabled;
uniform ivec2 uTileSize; /* uniform ivec2 uTileSize 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec2 uTileOrigin;
uniform vec3 uSunDirection;
flat in vec4 puffData; /* layout 호출의 후속 인자를 지정함: flat in vec4 puffData */
uniform sampler2D uNormalHeight,uPuffs;
uniform vec2 uViewport;
uniform float uAmbient,uSunIntensity; /* uniform float uAmbient,uSunIntensity 셰이더 입력·출력 인터페이스를 선언함 */
uniform int uNatural;
out vec4 finalColor;
void main(){ /* main 함수의 처리 범위를 정의함 */
    float z=texelFetch(uNormalHeight,ivec2(gl_FragCoord.xy),0).w;
    if(puffData.y<z-1.5)discard;
    vec2 uv=(floor(puffUv*16.0)+.5)/16.0; /* 텍스처좌표(uv): 초기값으로 (floor(puffUv*16.0)+.5)/16.0 이용 */
    vec4 puff;
    if(uNatural!=0){
        vec2 q=(puffUv-.5)*2.0; /* q: 초기값으로 (puffUv-.5)*2.0 이용 */
        float shape=2.0;
        uint seed=uint(puffData.z*65535.0);
        for(uint i=0u;i<5u;i++){ /* uint i=0u부터 i<5u 동안 반복함 */
            uint h=hashWord(seed+i*31u);
            vec2 center=vec2(randomUnit(h)-.5,randomUnit(h+1u)-.5)*.83;
            float radius=.40+randomUnit(h+2u)*.23; /* 반경(radius): 초기값으로 .40+randomUnit(h+2u)*.23 이용 */
            shape=min(shape,length(q-center)-radius);
        }
        if(shape>0.0)discard; /* shape>0.0 조건에 따라 분기함 */
        float shade=floor((noiseValue(q*2.4+puffData.z*11.0)+.12)*4.0)/4.0;
        puff=vec4(paletteSmoke(.38+shade*.28),1);
    }else puff=texture(uPuffs,vec2((floor(puffData.z*8.0)+uv.x)/8.0,(1.0+uv.y)*.5)); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    if(puff.a<.5)discard;
    /* 실제 게임(자연 모드)의 연기는 굴뚝 위에서 분명히 보이도록 진하게 시작해 위로 갈수록 옅어집니다. */
    float opacity=(1.0-puffData.x)*(1.0-puffData.x*.35)*smoothstep(0.0,.08,puffData.x)*(uNatural!=0?.46:.20);
    opacity=floor(opacity*16.0+(uNatural!=0?.5:0.0))/16.0;
    vec3 normal=normalize(vec3((puffUv.x-.5)*.65,.32,1.0)); /* 법선(normal): 초기값으로 단위 길이로 정규화한 벡터 이용 */
    vec3 radiance=vec3(.44+clamp(uAmbient,0.0,1.0)*.60);
    if(uSunEnabled!=0)radiance+=vec3(.34,.32,.27)*uSunIntensity*max(0.0,dot(normal,uSunDirection));
    vec2 projected=vec2(puffWorld.x,puffWorld.y-puffWorld.z*.9); /* projected: 초기값으로 vec2(puffWorld.x,puffWorld.y-puffWorld.z*.9) 이용 */
    ivec2 tile=ivec2(floor((projected-uTileOrigin)/16.0));
    if(all(greaterThanEqual(tile,ivec2(0)))&&all(lessThan(tile,uTileSize))){
        int offset=(tile.y*uTileSize.x+tile.x)*uLightTileStride; /* 오프셋(offset): 초기값으로 (tile.y*uTileSize.x+tile.x)*uLightTileStride 이용 */
        bool listed=lightWords[offset+1]==0u;
        int count=listed?int(lightWords[offset]):uLightCount;
        for(int i=0;i<count;i++){ /* int i=0부터 i<count 동안 반복함 */
            Light light=lights[listed?lightWords[offset+2+i]:uint(i)];
            vec3 delta=light.position.xyz-puffWorld;float distance=length(delta);
            if(distance>=light.position.w)continue; /* distance>=light.position.w이면 이번 항목을 건너뜀 */
            float attenuation=pow(1.0-distance/light.position.w,2.0)*light.color.w;
            float scatter=.28+.72*max(0.0,dot(normal,delta/max(distance,.01)));
            radiance+=light.color.rgb*attenuation*scatter*.65; /* radiance: light.color.rgb*attenuation*scatter*.65 더함 */
        }
    }
    vec3 color=puff.rgb*clamp(radiance,vec3(.28),vec3(1.35)); /* 색상(color): 초기값으로 puff.rgb*clamp(radiance,vec3(.28),vec3(1.35)) 이용 */
    finalColor=vec4(color*opacity,opacity);
}
