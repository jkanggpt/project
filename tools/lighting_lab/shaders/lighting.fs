#version 330
/* 모든 법선·수신점·광원·차폐 모양은 같은 월드 좌표입니다. */
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0; /* uniform sampler2D texture0 셰이더 입력·출력 인터페이스를 선언함 */
uniform sampler2D normalBuffer;
uniform sampler2D surfaceBuffer;
uniform vec2 worldOrigin; /* uniform vec2 worldOrigin 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec2 worldSize;
uniform vec3 sunDirection;
uniform vec3 sunColor; /* uniform vec3 sunColor 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec3 ambientColor;
uniform vec4 lightPosition[4];
uniform vec4 lightColor[4]; /* uniform vec4 lightColor[4] 셰이더 입력·출력 인터페이스를 선언함 */
uniform vec4 occluderCenter[64];
uniform vec4 occluderExtent[64];
uniform int occluderCount; /* uniform int occluderCount 셰이더 입력·출력 인터페이스를 선언함 */
uniform int displayMode;
uniform float exposure;
uniform float torchEnabled; /* uniform float torchEnabled 셰이더 입력·출력 인터페이스를 선언함 */
uniform float interiorEnabled;
uniform float clockTime;

bool planeClip(vec3 normal, float bound, vec3 p, vec3 d, inout float first, inout float last) { /* planeClip 함수의 처리 범위를 정의함 */
    float denominator = dot(normal, d);
    float distance = bound - dot(normal, p);
    if (abs(denominator) < 0.0000001) return distance >= 0.0; /* abs(denominator) < 0.0000001 조건에 따라 분기함 */
    float t = distance / denominator;
    if (denominator < 0.0) first = max(first, t);
    else last = min(last, t); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    return first <= last;
}
bool blocked(vec3 p, vec3 d, float limit, vec4 a, vec4 b) { /* 막힘 관련 처리를 수행함 */
    p -= a.xyz;
    float first = -100000.0;
    float last = limit; /* 마지막값(last): 초기값으로 한도(limit) 이용 */
    if (a.w > 0.5 && a.w < 1.5) {
        vec3 q = p / b.xyz;
        vec3 ray = d / b.xyz; /* ray: 초기값으로 d / b.xyz 이용 */
        float aa = dot(ray, ray);
        float bb = dot(q, ray);
        float cc = dot(q, q) - 1.0; /* cc: 초기값으로 dot(q, q) - 1.0 이용 */
        float discriminant = bb * bb - aa * cc;
        if (discriminant < 0.0) return false;
        first = (-bb - sqrt(discriminant)) / aa; /* 첫값(first): (-bb - sqrt(discriminant)) / aa 저장 */
        last = (-bb + sqrt(discriminant)) / aa;
    } else {
        if (!planeClip(vec3(1,0,0), b.x, p, d, first, last)) return false; /* !planeClip(vec3(1,0,0), b.x, p, d, first, last) 조건에 따라 분기함 */
        if (!planeClip(vec3(-1,0,0), b.x, p, d, first, last)) return false;
        if (!planeClip(vec3(0,1,0), b.y, p, d, first, last)) return false;
        if (!planeClip(vec3(0,-1,0), b.y, p, d, first, last)) return false; /* !planeClip(vec3(0,-1,0), b.y, p, d, first, last) 조건에 따라 분기함 */
        if (a.w > 1.5) {
            float slope = b.z / b.x;
            if (!planeClip(vec3(0,0,-1), 1.0, p, d, first, last)) return false; /* !planeClip(vec3(0,0,-1), 1.0, p, d, first, last) 조건에 따라 분기함 */
            if (!planeClip(vec3(slope,0,1), b.z, p, d, first, last)) return false;
            if (!planeClip(vec3(-slope,0,1), b.z, p, d, first, last)) return false;
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            if (!planeClip(vec3(0,0,-1), b.z, p, d, first, last)) return false;
            if (!planeClip(vec3(0,0,1), b.z, p, d, first, last)) return false; /* !planeClip(vec3(0,0,1), b.z, p, d, first, last) 조건에 따라 분기함 */
        }
    }
    return last > max(first, 0.02) && first < limit && last > 0.02; /* last > max(first, 0.02) && first < limit && last > 0.02 반환 */
}
float visibility(vec3 p, vec3 normal, vec3 direction, float distance) { /* 가시도 관련 처리를 수행함 */
    vec3 origin = p + normal * 0.48; /* 원점(origin): 초기값으로 p + normal * 0.48 이용 */
    for (int i = 0; i < 64; i++) {
        if (i >= occluderCount) break;
        if (blocked(origin, direction, distance - 0.2, occluderCenter[i], occluderExtent[i])) return 0.0; /* blocked(origin, direction, distance - 0.2, occluderCenter[i], occluderExtent[i]) 조건에 따라 분기함 */
    }
    return 1.0; /* 1.0 반환 */
}
vec3 illuminate(vec3 p, vec3 n, vec3 color, vec3 direction, float visible, float roughness) { /* illuminate 함수의 처리 범위를 정의함 */
    float diffuse = max(dot(n, direction), 0.0); /* diffuse: 초기값으로 dot(n, direction)·0.0 중 큰 값 이용 */
    vec3 view = normalize(vec3(0, 1, 1));
    vec3 halfway = normalize(direction + view);
    float specular = pow(max(dot(n, halfway), 0.0), mix(120.0, 12.0, roughness)); /* specular: 초기값으로 pow 반환값 이용 */
    specular *= mix(0.38, 0.025, roughness) * step(0.001, diffuse);
    return color * visible * (vec3(diffuse) + vec3(specular)); /* color * visible * (vec3(diffuse) + vec3(specular)) 반환 */
}
void main() { /* main 함수의 처리 범위를 정의함 */
    vec4 albedo = texture(texture0, fragTexCoord); /* 기본색(albedo): 초기값으로 텍스처 표본값 이용 */
    if (albedo.a < 0.5) { finalColor = vec4(0.025,0.04,0.06,1); return; }
    vec3 n = normalize(texture(normalBuffer, fragTexCoord).rgb * 2.0 - 1.0);
    vec4 data = texture(surfaceBuffer, fragTexCoord); /* 데이터(data): 초기값으로 텍스처 표본값 이용 */
    float height = data.r * 255.0 + data.g * (255.0 / 256.0);
    vec2 screen = worldOrigin + vec2(fragTexCoord.x, 1.0 - fragTexCoord.y) * worldSize;
    vec3 p = vec3(screen.x, screen.y + height, height); /* p: 초기값으로 vec3(screen.x, screen.y + height, height) 이용 */
    if (displayMode == 0) { finalColor = vec4(albedo.rgb,1); return; }
    if (displayMode == 3) { finalColor = vec4(n*.5+.5,1); return; }
    if (displayMode == 4) { finalColor = vec4(height/48.0, .15+height/64.0, .45-height/128.0, 1); return; } /* displayMode == 4 조건에 따라 분기함 */
    if (data.a < .15) n = normalize(n + vec3(.04*sin(p.x*.4+clockTime),.04*cos(p.y*.3+clockTime),0));
    vec3 base = pow(albedo.rgb, vec3(2.2));
    vec3 radiance = ambientColor * (.55 + .45*max(n.z,0.0)); /* radiance: 초기값으로 ambientColor * (.55 + .45*max(n.z,0.0)) 이용 */
    bool shadows = displayMode == 2 || displayMode == 5;
    vec3 sun = normalize(sunDirection);
    float sunVisible = shadows && dot(sunColor,vec3(1)) > .001 ? visibility(p,n,sun,512.0) : 1.0; /* sun 현재시야(sunVisible): 초기값으로 shadows && dot(sunColor,vec3(1)) > .001 ? visibility(p,n,sun,512.0) : 1.0 이용 */
    radiance += illuminate(p,n,sunColor,sun,sunVisible,data.a);
    float occlusion = sunVisible;
    for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
        vec3 delta = lightPosition[i].xyz - p;
        float distance = length(delta);
        float radius = lightPosition[i].w; /* 반경(radius): 초기값으로 lightPosition[i].w 이용 */
        if (radius <= 0.0 || distance >= radius || lightColor[i].a <= 0.0) continue;
        vec3 direction = delta / max(distance,.01);
        float attenuation = max(0.0,1.0-distance/radius); /* attenuation: 초기값으로 0.0·1.0-distance/radius 중 큰 값 이용 */
        attenuation = attenuation * attenuation * lightColor[i].a;
        float visible = shadows ? visibility(p,n,direction,distance) : 1.0;
        radiance += illuminate(p,n,lightColor[i].rgb*attenuation,direction,visible,data.a); /* radiance: illuminate 반환값 더함 */
        occlusion = min(occlusion, visible);
    }
    float emission = data.b > .8 ? torchEnabled*3.5 : interiorEnabled*2.4; /* 발광량(emission): 초기값으로 data.b > .8 ? torchEnabled*3.5 : interiorEnabled*2.4 이용 */
    vec3 result = base*radiance + base*data.b*emission;
    if (displayMode == 5) result = vec3(.10+.8*occlusion);
    else result = pow(vec3(1)-exp(-result*exposure),vec3(1.0/2.2)); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    finalColor = vec4(clamp(result,0.0,1.0),1);
}
