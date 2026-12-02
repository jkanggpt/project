layout(local_size_x=8,local_size_y=8) in;
layout(rgba16f,binding=0) writeonly uniform image2D fieldImage;
uniform ivec2 uChunk,uPageOffset; /* uniform ivec2 uChunk,uPageOffset 셰이더 입력·출력 인터페이스를 선언함 */
void main(){ /* main 함수의 처리 범위를 정의함 */
    ivec2 p=ivec2(gl_GlobalInvocationID.xy);
    if(any(greaterThanEqual(p,ivec2(128))))return; /* any(greaterThanEqual(p,ivec2(128)))이면 현재 처리를 종료함 */
    vec2 world=vec2(uChunk*128+p)+.5;
    imageStore(fieldImage,uPageOffset+p,terrainRaw(world)); /* 계산한 값을 출력 이미지 화소에 저장함 */
}
