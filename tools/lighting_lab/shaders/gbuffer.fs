#version 330
/* 원화의 알파로 잘라 세 화면 버퍼의 경계를 정확히 맞춥니다. */
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor; /* out vec4 finalColor 셰이더 입력·출력 인터페이스를 선언함 */
uniform sampler2D texture0;
uniform sampler2D normalAtlas;
uniform sampler2D surfaceAtlas; /* uniform sampler2D surfaceAtlas 셰이더 입력·출력 인터페이스를 선언함 */
uniform int bufferPass;
uniform float normalFlip;
void main() { /* main 함수의 처리 범위를 정의함 */
    vec4 albedo = texture(texture0, fragTexCoord);
    if (albedo.a < 0.5) discard;
    if (bufferPass == 0) finalColor = albedo; /* bufferPass == 0 조건에 따라 분기함 */
    else if (bufferPass == 1) {
        vec3 normal = texture(normalAtlas, fragTexCoord).rgb * 2.0 - 1.0;
        normal.x *= normalFlip; /* normal의 가로좌표(x): 법선 flip(normalFlip) 곱함 */
        finalColor = vec4(normal * 0.5 + 0.5, 1.0);
    } else finalColor = texture(surfaceAtlas, fragTexCoord); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
}
