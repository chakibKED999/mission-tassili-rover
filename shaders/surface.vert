#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
uniform mat4 model, viewProjection, lightProjection;
uniform mat3 normalMatrix;
out vec3 vWorld, vNormal;
out vec2 vUV;
out vec4 vLight;
void main(){
    vec4 p=model*vec4(position,1.0);
    vWorld=p.xyz; vNormal=normalMatrix*normal; vUV=uv; vLight=lightProjection*p;
    gl_Position=viewProjection*p;
}
