uniform vec2 uOrigin,uViewport;
uniform float uScale;
out vec2 groundWorld; /* out vec2 groundWorld 셰이더 입력·출력 인터페이스를 선언함 */
void main(){ /* main 함수의 처리 범위를 정의함 */
    const vec2 corners[3]=vec2[3](vec2(0,0),vec2(2,0),vec2(0,2));
    vec2 p=corners[gl_VertexID]; /* p: 초기값으로 corners[gl_VertexID] 이용 */
    groundWorld=uOrigin+p*uViewport/uScale;
    gl_Position=vec4(p.x*2.0-1.0,1.0-p.y*2.0,.998,1); /* gl 위치(gl_Position): vec4(p.x*2.0-1.0,1.0-p.y*2.0,.998,1) 저장 */
}
