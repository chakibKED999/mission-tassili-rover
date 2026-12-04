#version 330 core
in vec3 vWorld,vNormal;
in vec2 vUV;
in vec4 vLight;
out vec4 frag;
uniform vec3 tint,eye,sun;
uniform int material,shadowsOn,normalsOn;
uniform sampler2D albedo,normalMap,shadowMap;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){
    vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1)),f.x),f.y);
}
float shade(vec3 n){
    if(shadowsOn==0)return 1.;
    vec3 p=vLight.xyz/vLight.w*.5+.5;
    if(any(lessThan(p,vec3(0)))||any(greaterThan(p,vec3(1))))return 1.;
    float bias=max(.00115*(1.-dot(n,sun)),.00036);
    vec2 texel=1./vec2(textureSize(shadowMap,0));float lit=0.;
    for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)
        lit+=step(p.z-bias,texture(shadowMap,p.xy+vec2(x,y)*texel).r);
    return lit/9.;
}
vec3 perturbed(vec3 n,float strength){
    vec3 p1=dFdx(vWorld),p2=dFdy(vWorld); vec2 u1=dFdx(vUV),u2=dFdy(vUV);
    vec3 t=cross(p2,n)*u1.x+cross(n,p1)*u2.x;
    vec3 b=cross(p2,n)*u1.y+cross(n,p1)*u2.y;
    float k=inversesqrt(max(max(dot(t,t),dot(b,b)),1e-12));
    vec3 sampled=texture(normalMap,vUV).xyz*2.-1.;
    return normalize(n*sampled.z+strength*k*(t*sampled.x+b*sampled.y));
}
void main(){
    vec3 base=tint,n=normalize(vNormal);
    if(material==1 || material==2){
        vec3 tex=texture(albedo,vUV).rgb; base*=tex;
        if(normalsOn!=0)n=perturbed(n, material==1?.67:.85);
        if(material==1)base*=mix(.84,1.15,noise(vWorld.xz*.37));
    }
    if(material==3){
        vec2 face=vec2(vWorld.x+vWorld.z*.73,vWorld.y);
        float strata=vWorld.y*5.0+noise(vWorld.xz*.32)*1.8;
        float str=sin(strata)*.043+smoothstep(.77,.96,fract(strata*.41))*.072;
        float weather=noise(face*vec2(1.1,2.3))*.11+noise(face*vec2(3.7,11.))*.055;
        base*=.84+str+weather;
    }
    float vis=shade(n),diff=max(dot(n,sun),0.0);
    vec3 V=normalize(eye-vWorld),H=normalize(V+sun);
    float spec=pow(max(dot(n,H),0.),material==4?82.:24.);
    vec3 linear=pow(max(base,vec3(0)),vec3(2.2));
    vec3 ambient=mix(vec3(.40,.32,.27),vec3(.54,.59,.68),n.y*.5+.5);
    vec3 light=linear*(ambient+vec3(1.28,1.12,.91)*diff*vis);
    light+=vec3(1,.88,.74)*spec*vis*(material==4?.40:material==5?.018:.035);
    if(material==6)light+=linear*.65;
    vec3 rgb=pow(max(light,vec3(0)),vec3(1./2.2));
    float fog=1.-exp(-pow(length(eye-vWorld)*.018,1.45));
    frag=vec4(mix(rgb,vec3(.85,.66,.50),fog*.85),1.);
}
