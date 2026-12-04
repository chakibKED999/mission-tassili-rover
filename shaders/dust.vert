#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in float life;
layout(location=2) in float size;
uniform mat4 viewProjection;
uniform float viewportScale;
out float age;
void main(){
    gl_Position=viewProjection*vec4(position,1); age=life;
    gl_PointSize=clamp(size*(1.+life)*viewportScale/max(.15,gl_Position.w),1.,100.);
}
