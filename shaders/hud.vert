#version 330 core
layout(location=0) in vec2 pos;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 color;
uniform vec2 viewport;
out vec2 texCoord;out vec4 ink;
void main(){gl_Position=vec4(pos/viewport*vec2(2,-2)+vec2(-1,1),0,1);texCoord=uv;ink=color;}
