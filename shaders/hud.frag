#version 330 core
in vec2 texCoord;in vec4 ink;out vec4 frag;
uniform sampler2D atlas;
void main(){float coverage=texCoord.x<0.?1.:texture(atlas,texCoord).r;frag=vec4(ink.rgb,ink.a*coverage);}
