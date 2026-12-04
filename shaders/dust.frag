#version 330 core
in float age;out vec4 frag;
void main(){
    vec2 q=gl_PointCoord*2.-1.;
    float alpha=(1.-smoothstep(.10,1.,dot(q,q)))*(1.-age)*smoothstep(0.,.13,age);
    frag=vec4(.85,.67,.46,alpha*.38);
}
