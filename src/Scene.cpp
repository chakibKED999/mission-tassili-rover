#include "Scene.hpp"
namespace tassili {
namespace {
mat4 tr(vec3 v){return glm::translate(mat4(1),v);}
mat4 sc(vec3 v){return glm::scale(mat4(1),v);}
mat4 turn(float angle,vec3 axis){return glm::rotate(mat4(1),angle,axis);}
mat4 local(vec3 pos,vec3 size){return tr(pos)*sc(size);}
const vec3 ceramic(.85f,.83f,.73f), orange(.93f,.39f,.12f), ink(.105f,.145f,.16f),
    metal(.46f,.53f,.54f),rubber(.145f,.155f,.15f),gold(.82f,.61f,.25f),light(.59f,.91f,.91f);
struct Builder {
    std::vector<Item>& list;
    mat4 parent;
    void part(Shape shape,const mat4& model,vec3 c,Material m=Paint) const {
        list.push_back({shape,parent*model,c,m,true});
    }
    void box(vec3 pos,vec3 size,vec3 color,Material m=Paint) const {part(Box,local(pos,size),color,m);}
    void shaft(vec3 a,vec3 b,float dia,vec3 color,Material m=Metal) const {
        vec3 axis=glm::normalize(b-a),ref=std::abs(axis.y)<.90f?vec3(0,1,0):vec3(1,0,0);
        vec3 x=glm::normalize(glm::cross(axis,ref)),z=glm::cross(x,axis);
        mat4 basis(1);basis[0]=glm::vec4(x,0);basis[1]=glm::vec4(axis,0);basis[2]=glm::vec4(z,0);
        part(Cylinder,tr((a+b)*.5f)*basis*sc({dia,glm::length(b-a),dia}),color,m);
    }
};
}
std::vector<Item> landscape() {
    std::vector<Item> world{{Ground,mat4(1),{1.02f,.96f,.87f},Sand,false}};
    unsigned seed=143;
    auto rnd=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;};
    // Broken groups of mesas, with gaps that reveal the more distant ridge.
    for(int band=0;band<2;band++) {
        int count=band?53:27;
        for(int i=0;i<count;i++) {
            float a=(i+.25f*rnd())*2*pi/count;
            float dist=band?39.f+9*rnd():19.f+9*rnd();
            float x=std::cos(a)*dist,z=std::sin(a)*dist;
            float mass=.45f+.45f*std::cos(3*a+1.2f);
            float w=(band?4.2f:1.45f)+mass*2.6f+rnd()*1.35f;
            float h=(band?2.4f:1.1f)+mass*(band?4.8f:3.8f)+rnd()*1.25f;
            vec3 color=glm::mix(vec3(.57f,.35f,.23f),vec3(.76f,.49f,.32f),rnd());
            mat4 model=tr({x,terrainHeight(x,z)-.50f,z})*turn(rnd()*pi,{0,1,0})*sc({w,h,w*(.60f+rnd()*.35f)});
            world.push_back({Shape(MesaA+i%3),model,color,Sandstone,false});
        }
    }
    // Peripheral stones leave a clear, flat driving area for the collection.
    for(int i=0;i<65;i++) {
        float a=2*pi*rnd(),d=9.2f+10*rnd(),x=d*std::cos(a),z=d*std::sin(a);
        float size=.18f+rnd()*rnd()*1.6f;
        mat4 m=tr({x,terrainHeight(x,z)+size*.20f,z})*turn(rnd()*6.28f,{0,1,0})*sc({size*1.45f,size*.60f,size});
        world.push_back({Rock,m,{.97f,.86f,.72f},Stone,d<14.f});
    }
    return world;
}
void appendRover(std::vector<Item>& items,const Mission& s) {
    Builder b{items,s.base()};
    b.part(Chassis,local({0,.54f,.03f},{1.24f,.32f,1.83f}),ink);
    b.part(Chassis,local({0,.735f,.03f},{1.23f,.32f,1.79f}),ceramic);
    for(float side:{-1.f,1.f}) {
        // Photovoltaic wings with separate cell rows and metal busbars.
        b.shaft({side*.45f,.76f,-.21f},{side*.76f,.91f,-.21f},.057f,metal);
        Builder panel{items,b.parent*tr({side*.72f,.92f,-.15f})*turn(side*-.13f,{0,0,1})};
        panel.box({0,0,0},{.39f,.055f,1.19f},metal,Metal);
        panel.box({0,.035f,0},{.363f,.016f,1.15f},ink);
        for(int row=0;row<6;row++) for(int col=0;col<2;col++) {
            float px=(col-.5f)*.176f,pz=(row-2.5f)*.185f;
            panel.box({px,.051f,pz},{.164f,.008f,.175f},row%2?vec3(.14f,.255f,.36f):vec3(.16f,.29f,.38f),Metal);
            panel.box({px,.056f,pz},{.009f,.003f,.17f},{.51f,.61f,.65f},Metal);
        }
        b.box({side*.598f,.70f,.02f},{.027f,.070f,1.32f},orange);
        b.shaft({side*.54f,.48f,-.72f},{side*.66f,.57f,-.12f},.082f,metal);
        b.shaft({side*.66f,.57f,-.12f},{side*.69f,.35f,.00f},.082f,metal);
        b.shaft({side*.67f,.35f,.79f},{side*.58f,.51f,.06f},.092f,metal);
        for(float z:{-.79f,0.f,.79f}) {
            const mat4 hub=b.parent*tr({side*.71f,.35f,z})*turn(s.wheel,{1,0,0});
            Builder tire{items,hub};
            tire.shaft({-.124f,0,0},{.124f,0,0},.64f,rubber,Rubber);
            for(int j=0;j<16;j++) {
                mat4 tread=turn(2*pi*j/16,{1,0,0})*tr({0,.320f,0})*
                    turn(side*.18f,{0,1,0})*sc({.26f,.060f,.067f});
                tire.part(Box,tread,ink,Rubber);
            }
            tire.shaft({side*.12f,0,0},{side*.142f,0,0},.48f,ink);
            tire.shaft({side*.14f,0,0},{side*.155f,0,0},.36f,ceramic);
            tire.shaft({side*.15f,0,0},{side*.176f,0,0},.17f,orange);
            for(int j=0;j<6;j++){
                mat4 spoke=turn(2*pi*j/6,{1,0,0})*tr({side*.156f,.121f,0})*sc({.014f,.065f,.038f});
                tire.part(Box,spoke,metal,Metal);
            }
        }
    }
    b.part(Chassis,local({0,.879f,.68f},{.75f,.068f,.30f}),orange);
    for(int i=0;i<7;i++) b.box({-.24f+i*.080f,.918f,.68f},{.035f,.015f,.17f},ink);
    // Open sample tray, thermal ribs and camera mast.
    b.box({0,.814f,-.69f},{.94f,.09f,.65f},ink);
    for(float x:{-.46f,.46f}) b.box({x,.94f,-.69f},{.043f,.23f,.66f},orange);
    for(float z:{-.99f,-.395f}) b.box({0,.924f,z},{.94f,.20f,.045f},ceramic);
    for(int i=0;i<7;i++) b.box({-.42f,.905f,-.24f+i*.074f},{.16f,.028f,.035f},ink);
    b.shaft({-.40f,.87f,-.20f},{-.40f,1.75f,-.20f},.07f,metal);
    b.shaft({-.40f,.99f,-.20f},{-.40f,1.14f,-.20f},.13f,orange);
    b.part(Chassis,local({-.40f,1.78f,-.17f},{.45f,.21f,.27f}),ceramic);
    for(float x:{-.50f,-.32f}) {
        b.shaft({x,1.78f,-.055f},{x,1.78f,-.005f},.11f,ink);
        b.shaft({x,1.78f,-.004f},{x,1.78f,.008f},.067f,{.15f,.39f,.48f},Metal);
    }
    b.shaft({.43f,.85f,-.48f},{.46f,1.64f,-.50f},.022f,metal);
    b.shaft({.46f,1.56f,-.50f},{.46f,1.68f,-.50f},.049f,orange);
    for(float x:{-.41f,.41f}) {
        b.box({x,.72f,.897f},{.20f,.096f,.06f},ink);
        b.box({x,.72f,.933f},{.154f,.053f,.014f},light,Lamp);
    }
    for(int j=0;j<5;j++) b.box({-.15f+j*.075f,.60f,.935f},{.043f,.07f,.02f},metal);
    // Each link is expressed in the rover frame. Both joints share the turret's axis.
    Arm a=s.arm(); vec3 side(std::cos(a.angle),0,-std::sin(a.angle));
    b.shaft(a.shoulder-vec3(0,.14f,0),a.shoulder,.47f,ink);
    for(float sign:{-1.f,1.f}) {
        vec3 offset=side*(sign*.117f);
        b.shaft(a.shoulder+offset,a.elbow+offset,.109f,orange,Paint);
        b.shaft(a.elbow+offset*.80f,a.wrist+offset*.80f,.091f,ceramic,Paint);
    }
    b.shaft(a.shoulder,a.elbow,.106f,metal);
    b.shaft(a.elbow,a.wrist,.074f,ink);
    for(vec3 joint:{a.shoulder,a.elbow,a.wrist}) {
        b.shaft(joint-side*.155f,joint+side*.155f,.19f,ink);
        b.shaft(joint-side*.173f,joint-side*.155f,.113f,gold);
        b.shaft(joint+side*.155f,joint+side*.173f,.113f,gold);
    }
    Builder hand{items,b.parent*tr(a.grip)*turn(a.angle,{0,1,0})};
    hand.box({0,.255f,0},{.52f,.095f,.16f},metal,Metal);
    for(float sign:{-1.f,1.f}) {
        float x=a.aperture*sign;
        hand.box({x,.146f,0},{.058f,.22f,.15f},orange);
        hand.box({x,.032f,0},{.069f,.081f,.16f},ink,Rubber);
    }
    items.push_back({Rock,tr(s.rock)*turn(s.rockYaw,{0,1,0})*sc({.40f,.37f,.36f}),{1.13f,1.04f,.95f},Stone,true});
}
}
