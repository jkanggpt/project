in vec2 puffUv;
in vec3 puffWorld;
layout(std430,binding=1) readonly buffer Lights {Light lights[];};
layout(std430,binding=3) readonly buffer LightTiles {uint lightWords[];};
uniform int uLightCount,uLightTileStride,uSunEnabled;
uniform ivec2 uTileSize;
uniform vec2 uTileOrigin;
uniform vec3 uSunDirection;
flat in vec4 puffData;
uniform sampler2D uNormalHeight,uPuffs;
uniform vec2 uViewport;
uniform float uAmbient,uSunIntensity;
uniform int uNatural;
out vec4 finalColor;
void main(){
    float z=texelFetch(uNormalHeight,ivec2(gl_FragCoord.xy),0).w;
    if(puffData.y<z-1.5)discard;
    vec2 uv=(floor(puffUv*16.0)+.5)/16.0;
    vec4 puff;
    if(uNatural!=0){
        vec2 q=(puffUv-.5)*2.0;
        float shape=2.0;
        uint seed=uint(puffData.z*65535.0);
        for(uint i=0u;i<5u;i++){
            uint h=hashWord(seed+i*31u);
            vec2 center=vec2(randomUnit(h)-.5,randomUnit(h+1u)-.5)*.83;
            float radius=.40+randomUnit(h+2u)*.23;
            shape=min(shape,length(q-center)-radius);
        }
        if(shape>0.0)discard;
        float shade=floor((noiseValue(q*2.4+puffData.z*11.0)+.12)*4.0)/4.0;
        puff=vec4(paletteSmoke(.38+shade*.28),1);
    }else puff=texture(uPuffs,vec2((floor(puffData.z*8.0)+uv.x)/8.0,(1.0+uv.y)*.5));
    if(puff.a<.5)discard;
    /* 실제 게임(자연 모드)의 연기는 굴뚝 위에서 분명히 보이도록 진하게 시작해 위로 갈수록 옅어집니다. */
    float opacity=(1.0-puffData.x)*(1.0-puffData.x*.35)*smoothstep(0.0,.08,puffData.x)*(uNatural!=0?.46:.20);
    opacity=floor(opacity*16.0+(uNatural!=0?.5:0.0))/16.0;
    vec3 normal=normalize(vec3((puffUv.x-.5)*.65,.32,1.0));
    vec3 radiance=vec3(.44+clamp(uAmbient,0.0,1.0)*.60);
    if(uSunEnabled!=0)radiance+=vec3(.34,.32,.27)*uSunIntensity*max(0.0,dot(normal,uSunDirection));
    vec2 projected=vec2(puffWorld.x,puffWorld.y-puffWorld.z*.9);
    ivec2 tile=ivec2(floor((projected-uTileOrigin)/16.0));
    if(all(greaterThanEqual(tile,ivec2(0)))&&all(lessThan(tile,uTileSize))){
        int offset=(tile.y*uTileSize.x+tile.x)*uLightTileStride;
        bool listed=lightWords[offset+1]==0u;
        int count=listed?int(lightWords[offset]):uLightCount;
        for(int i=0;i<count;i++){
            Light light=lights[listed?lightWords[offset+2+i]:uint(i)];
            vec3 delta=light.position.xyz-puffWorld;float distance=length(delta);
            if(distance>=light.position.w)continue;
            float attenuation=pow(1.0-distance/light.position.w,2.0)*light.color.w;
            float scatter=.28+.72*max(0.0,dot(normal,delta/max(distance,.01)));
            radiance+=light.color.rgb*attenuation*scatter*.65;
        }
    }
    vec3 color=puff.rgb*clamp(radiance,vec3(.28),vec3(1.35));
    finalColor=vec4(color*opacity,opacity);
}
