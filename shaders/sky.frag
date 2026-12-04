#version 330 core
in vec2 ndc;out vec4 frag;
uniform mat4 inverseViewProjection;
uniform vec3 eye,sun;
void main(){
    vec4 farPoint=inverseViewProjection*vec4(ndc,1.,1.);
    vec3 d=normalize(farPoint.xyz/farPoint.w-eye);
    float h=smoothstep(-.04,.64,d.y);
    vec3 col=mix(vec3(.92,.73,.55),vec3(.38,.62,.72),pow(h,.68));
    float glow=max(dot(d,sun),0.);
    col+=vec3(.28,.16,.045)*pow(glow,19.)+vec3(.69,.62,.43)*smoothstep(.99935,.99976,glow);
    frag=vec4(col,1);
}
