/* 차폐체를 화면 16화소 칸 목록에 흩어 넣습니다(차폐체 하나당 한 스레드).
   예전처럼 칸마다 모든 차폐체를 도는 대신, 각 차폐체가 그림자가 닿을 수 있는 칸에만 원자적으로
   추가하므로 비용이 실제 덮는 칸 수에 비례합니다. 목록이 넘친 칸은 넘침 표식을 세우고 사용하는 쪽이
   전체 차폐체를 순회하므로 결과는 그대로입니다. 결과는 최댓값으로 합치므로 칸 안의 순서와 무관합니다.
   uPass 0: 칸 목록 비우기, 1: 흩어 넣기. */
layout(local_size_x=64) in;
uniform int uPass;
void append(int offset,uint index,bool staticList){ /* append 함수의 처리 범위를 정의함 */
    if(staticList){
        uint slot=atomicAdd(staticWords[offset],1u);
        if(slot<uint(TILE_LIMIT))staticWords[offset+2+int(slot)]=index;else atomicOr(staticWords[offset+1],1u); /* slot<uint(TILE_LIMIT) 조건에 따라 분기함 */
    }else{
        uint slot=atomicAdd(tileWords[offset],1u);
        if(slot<uint(TILE_LIMIT))tileWords[offset+2+int(slot)]=index;else atomicOr(tileWords[offset+1],1u); /* slot<uint(TILE_LIMIT) 조건에 따라 분기함 */
    }
}
void scatter(vec4 bounds,uint index,bool staticList){ /* scatter 함수의 처리 범위를 정의함 */
    bounds+=vec4(-3,-3,3,3);
    ivec2 first=ivec2(floor((bounds.xy-uTileOrigin)/16.0-.001));
    ivec2 last=ivec2(floor((bounds.zw-uTileOrigin)/16.0)); /* 마지막값(last): 초기값으로 ivec2(floor((bounds.zw-uTileOrigin)/16.0)) 이용 */
    first=max(first,ivec2(0));last=min(last,uTileSize-1);
    if(any(greaterThan(first,last)))return;
    for(int y=first.y;y<=last.y;y++)for(int x=first.x;x<=last.x;x++) /* int y=first.y부터 y<=last.y 동안 반복함 */
        append((y*uTileSize.x+x)*TILE_STRIDE,index,staticList);
}
void main(){ /* main 함수의 처리 범위를 정의함 */
    uint id=gl_GlobalInvocationID.x;
    if(uPass==0){
        if(id>=uint(uTileSize.x*uTileSize.y))return; /* id>=uint(uTileSize.x*uTileSize.y)이면 현재 처리를 종료함 */
        int offset=int(id)*TILE_STRIDE;
        tileWords[offset]=0u;tileWords[offset+1]=0u;staticWords[offset]=0u;staticWords[offset+1]=0u;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if(id>=uint(uCasterCount))return;
    Caster c=casters[id]; /* c: 초기값으로 casters[id] 이용 */
    float top=c.center.z+c.extent.z;
    vec4 bounds=vec4(c.center.xy-c.extent.xy-vec2(0,.9*top),c.center.xy+c.extent.xy);
    if(c.contactProfile.x>.5&&c.contactProfile.z>0.0){ /* c.contactProfile.x>.5&&c.contactProfile.z>0.0 조건에 따라 분기함 */
        bounds.xy=min(bounds.xy,c.contact.xy-vec2(32,48)*c.contact.zw);
        bounds.zw=max(bounds.zw,c.contact.xy+vec2(32,1)*c.contact.zw); /* bounds의 zw: bounds.zw·c.contact.xy+vec2(32,1)*c.contac… 중 큰 값 저장 */
    }
    if(uSunEnabled!=0){
        vec2 push=-uSunDirection.xy/max(.05,uSunDirection.z)*top; /* push: 초기값으로 -uSunDirection.xy/max(.05,uSunDirection.z)*top 이용 */
        bounds.xy=min(bounds.xy,c.center.xy-c.extent.xy+push);
        bounds.zw=max(bounds.zw,c.center.xy+c.extent.xy+push); /* bounds의 zw: bounds.zw·c.center.xy+c.extent.xy+push 중 큰 값 저장 */
    }
    for(int k=0;k<min(uLightCount,16);k++){
        Light light=lights[k]; /* 광원(light): 초기값으로 lights[k] 이용 */
        if(distance(c.center.xyz,light.position.xyz)>light.position.w+length(c.extent.xyz))continue;
        vec4 lamp=vec4(light.position.xy-light.position.w*vec2(1,1.35)-vec2(0,.9*light.position.z),light.position.xy+light.position.w*vec2(1,1.35));
        bounds.xy=min(bounds.xy,lamp.xy);bounds.zw=max(bounds.zw,lamp.zw); /* bounds의 xy: 두 값의 최솟값 저장 */
    }
    scatter(bounds,id,false);
    /* 작은 이동 광원(16개 예산 밖)은 가까운 고정 벽의 간략 차폐만 쓰므로 고정 차폐체 목록만 48화소 넓힙니다. */
    if(c.tags.y==0u)scatter(bounds+vec4(-48,-48,48,48),id,true);
}
