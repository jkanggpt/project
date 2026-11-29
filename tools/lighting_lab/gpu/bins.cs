/* 차폐체를 화면 16화소 칸 목록에 흩어 넣습니다(차폐체 하나당 한 스레드).
   예전처럼 칸마다 모든 차폐체를 도는 대신, 각 차폐체가 그림자가 닿을 수 있는 칸에만 원자적으로
   추가하므로 비용이 실제 덮는 칸 수에 비례합니다. 목록이 넘친 칸은 넘침 표식을 세우고 사용하는 쪽이
   전체 차폐체를 순회하므로 결과는 그대로입니다. 결과는 최댓값으로 합치므로 칸 안의 순서와 무관합니다.
   uPass 0: 칸 목록 비우기, 1: 흩어 넣기. */
layout(local_size_x=64) in;
uniform int uPass;
void append(int offset,uint index,bool staticList){
    if(staticList){
        uint slot=atomicAdd(staticWords[offset],1u);
        if(slot<uint(TILE_LIMIT))staticWords[offset+2+int(slot)]=index;else atomicOr(staticWords[offset+1],1u);
    }else{
        uint slot=atomicAdd(tileWords[offset],1u);
        if(slot<uint(TILE_LIMIT))tileWords[offset+2+int(slot)]=index;else atomicOr(tileWords[offset+1],1u);
    }
}
void scatter(vec4 bounds,uint index,bool staticList){
    bounds+=vec4(-3,-3,3,3);
    ivec2 first=ivec2(floor((bounds.xy-uTileOrigin)/16.0-.001));
    ivec2 last=ivec2(floor((bounds.zw-uTileOrigin)/16.0));
    first=max(first,ivec2(0));last=min(last,uTileSize-1);
    if(any(greaterThan(first,last)))return;
    for(int y=first.y;y<=last.y;y++)for(int x=first.x;x<=last.x;x++)
        append((y*uTileSize.x+x)*TILE_STRIDE,index,staticList);
}
void main(){
    uint id=gl_GlobalInvocationID.x;
    if(uPass==0){
        if(id>=uint(uTileSize.x*uTileSize.y))return;
        int offset=int(id)*TILE_STRIDE;
        tileWords[offset]=0u;tileWords[offset+1]=0u;staticWords[offset]=0u;staticWords[offset+1]=0u;
        return;
    }
    if(id>=uint(uCasterCount))return;
    Caster c=casters[id];
    float top=c.center.z+c.extent.z;
    vec4 bounds=vec4(c.center.xy-c.extent.xy-vec2(0,.9*top),c.center.xy+c.extent.xy);
    if(c.contactProfile.x>.5&&c.contactProfile.z>0.0){
        bounds.xy=min(bounds.xy,c.contact.xy-vec2(32,48)*c.contact.zw);
        bounds.zw=max(bounds.zw,c.contact.xy+vec2(32,1)*c.contact.zw);
    }
    if(uSunEnabled!=0){
        vec2 push=-uSunDirection.xy/max(.05,uSunDirection.z)*top;
        bounds.xy=min(bounds.xy,c.center.xy-c.extent.xy+push);
        bounds.zw=max(bounds.zw,c.center.xy+c.extent.xy+push);
    }
    for(int k=0;k<min(uLightCount,16);k++){
        Light light=lights[k];
        if(distance(c.center.xyz,light.position.xyz)>light.position.w+length(c.extent.xyz))continue;
        vec4 lamp=vec4(light.position.xy-light.position.w*vec2(1,1.35)-vec2(0,.9*light.position.z),light.position.xy+light.position.w*vec2(1,1.35));
        bounds.xy=min(bounds.xy,lamp.xy);bounds.zw=max(bounds.zw,lamp.zw);
    }
    scatter(bounds,id,false);
    /* 작은 이동 광원(16개 예산 밖)은 가까운 고정 벽의 간략 차폐만 쓰므로 고정 차폐체 목록만 48화소 넓힙니다. */
    if(c.tags.y==0u)scatter(bounds+vec4(-48,-48,48,48),id,true);
}
