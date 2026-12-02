layout(local_size_x=64) in;
layout(std430,binding=0) buffer Particles{Particle particles[];};
layout(std430,binding=1) readonly buffer Emitters{Emitter emitters[];}; /* layout(std430,binding=1) readonly buffer Emitters 배치·바인딩·실행 그룹을 지정함 */
uniform int uEmitterCount,uParticleCount;
uniform int uNatural;
uniform int uProbe; /* uniform int uProbe 셰이더 입력·출력 인터페이스를 선언함 */
uniform float uDelta,uTime;
uniform vec2 uMap;
uniform sampler2D uWind; /* uniform sampler2D uWind 셰이더 입력·출력 인터페이스를 선언함 */
void main(){ /* main 함수의 처리 범위를 정의함 */
    uint id=gl_GlobalInvocationID.x;
    if(id>=uint(uParticleCount))return; /* id>=uint(uParticleCount)이면 현재 처리를 종료함 */
    if(uEmitterCount==0||id>=uint(uEmitterCount)*32u){particles[id].settings.w=0.0;return;}
    if(uProbe!=0){
        Particle probe; /* probe 저장 공간을 선언함 */
        probe.position=vec4(emitters[0].position.xyz,.45);
        probe.velocity=vec4(0,0,0,1);
        probe.settings=vec4(1.5,.3,emitters[0].settings.x,(uProbe==2||id==0u)?1.0:0.0); /* probe의 settings: vec4(1.5,.3,emitters[0].settings.x,(uProbe==2||id==0u)?1.0:0.0) 저장 */
        particles[id]=probe;return;
    }
    uint e=id%uint(uEmitterCount); /* e: 초기값으로 id%uint(uEmitterCount) 이용 */
    Emitter emitter=emitters[e];Particle p=particles[id];
    uint seed=hashWord((id/uint(uEmitterCount)+uint(emitter.settings.x)*9319u)^uWorldSeed);
    float life=2.8+randomUnit(seed)*3.0; /* life: 초기값으로 2.8+randomUnit(seed)*3.0 이용 */
    if(p.settings.w==0.0||p.position.w>=life||p.settings.z!=emitter.settings.x){
        float age=p.settings.w==0.0?randomUnit(seed+4u)*life:0.0;
        p.position=vec4(emitter.position.xyz,age); /* p의 위치(position): vec4(emitter.position.xyz,age) 저장 */
        vec2 wind=texture(uWind,emitter.position.xy/uMap).xy;
        p.velocity=vec4(wind*2.4,(3.3+randomUnit(seed+2u)*2.2)*(uNatural!=0?4.0:1.0),life);
        p.position.xyz+=p.velocity.xyz*age; /* p.position.xyz: p.velocity.xyz*age 더함 */
        p.settings=vec4(.8+randomUnit(seed+3u)*1.5,randomUnit(seed+5u),emitter.settings.x,1);
    }
    vec2 wind=texture(uWind,p.position.xy/uMap).xy; /* 바람(wind): 초기값으로 texture(uWind,p.position.xy/uMap).xy 이용 */
    p.velocity.xy=mix(p.velocity.xy,wind*2.8,clamp(uDelta*.8,0.0,1.0));
    p.position.xyz+=p.velocity.xyz*uDelta;
    p.position.w+=uDelta; /* p.position.w: u 변화량(uDelta) 더함 */
    particles[id]=p;
}
