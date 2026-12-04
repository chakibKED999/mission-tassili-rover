#include "Mission.hpp"
namespace tassili {
namespace {
float smooth(float x) { x = std::clamp(x, 0.f, 1.f); return x*x*(3.f-2.f*x); }
// Radius around the turret, contact height, turret angle and finger half-spacing.
struct Pose { float r, y, angle, gap; };
constexpr Pose ready{1.08f, 1.24f, 0, .34f};
constexpr Pose reach{1.60f, .185f, 0, .34f};
constexpr Pose closed{1.60f, .185f, 0, .19f};
constexpr Pose carry{1.08f, 1.55f, 0, .19f};
constexpr Pose aboveBin{.95f, 1.55f, pi, .19f};
constexpr Pose inBin{.95f, 1.045f, pi, .19f};
constexpr Pose openBin{.95f, 1.045f, pi, .34f};
Pose mixPose(Pose a, Pose b, float t) {
    t = smooth(t);
    return {glm::mix(a.r,b.r,t),glm::mix(a.y,b.y,t),glm::mix(a.angle,b.angle,t),glm::mix(a.gap,b.gap,t)};
}
Pose pose(Phase phase, float t) {
    switch (phase) {
    case Phase::Reach: return mixPose(ready,reach,t/.90f);
    case Phase::Closing: return mixPose(reach,closed,t/.32f);
    case Phase::Lift: return mixPose(closed,carry,t/.85f);
    case Phase::Miss: return mixPose(closed,ready,t/.80f);
    case Phase::Carry: return carry;
    case Phase::Swing: return mixPose(carry,aboveBin,t/1.65f);
    case Phase::Lower: return mixPose(aboveBin,inBin,t/.70f);
    case Phase::Open: return mixPose(inBin,openBin,t/.32f);
    case Phase::Return: {
        Pose high{aboveBin.r,aboveBin.y,pi,.34f};
        return t < .55f ? mixPose(openBin,high,t/.55f) : mixPose(high,ready,(t-.55f)/1.45f);
    }
    default: return ready;
    }
}
}
Arm Mission::arm() const {
    const Pose p = pose(phase,phaseTime);
    const vec3 pivot(0,1.01f,.26f), radial(std::sin(p.angle),0,std::cos(p.angle));
    const vec3 grip = pivot + radial*p.r + vec3(0,p.y-pivot.y,0);
    const vec3 wrist = grip + vec3(0,.27f,0);
    // Planar two-link inverse kinematics in the rotating plane of the turret.
    constexpr float upper=.98f, fore=1.03f;
    const float dy=wrist.y-pivot.y, d=std::hypot(p.r,dy);
    const float shoulderAngle=std::atan2(dy,p.r) +
        std::acos(std::clamp((upper*upper+d*d-fore*fore)/(2.f*upper*d),-1.f,1.f));
    return {pivot,pivot+upper*(radial*std::cos(shoulderAngle)+vec3(0,std::sin(shoulderAngle),0)),
            wrist,grip,p.gap,p.angle};
}
mat4 Mission::base() const {
    return glm::rotate(glm::translate(mat4(1),vec3(position.x,0,position.y)),yaw,vec3(0,1,0));
}
vec3 Mission::toWorld(vec3 local) const { return vec3(base()*glm::vec4(local,1)); }
vec3 Mission::pickup() const { return toWorld({0,.185f,1.86f}); }
float Mission::error() const { return glm::length(pickup()-rock); }
bool Mission::aligned() const {
    const vec3 relative = vec3(glm::inverse(base())*glm::vec4(rock,1)) - vec3(0,.185f,1.86f);
    return !attached && !stored && std::abs(relative.x)<.105f &&
           std::abs(relative.z)<.14f && std::abs(relative.y)<.12f;
}
void Mission::enter(Phase p) { phase=p; phaseTime=0; }
void Mission::action() {
    if (phase==Phase::Ready) { missed=false; enter(Phase::Reach); }
    else if (phase==Phase::Carry) enter(Phase::Swing);
}
void Mission::startDemo() { *this=Mission{}; demoStep=0; }
void Mission::advanceDemo(float dt,float& throttle) {
    demoWait+=dt;
    switch(demoStep) {
    case 0: if(demoWait>.8f) {action(); demoStep=1;} break;
    case 1: if(phase==Phase::Ready && missed) {demoStep=2; demoWait=0;} break;
    case 2:
        if(demoWait>.6f) {
            if(error()>.04f) throttle=std::min(1.f,error()/(1.45f*dt));
            else {action(); demoStep=3;}
        }
        break;
    case 3: if(phase==Phase::Carry) {demoStep=4; demoWait=0;} break;
    case 4: if(demoWait<.9f) throttle=.65f;
            else if(demoWait>1.6f) {action(); demoStep=5;} break;
    case 5: if(phase==Phase::Done) demoStep=-1; break;
    }
}
float Mission::random() { seed=1664525u*seed+1013904223u; return float(seed>>8)/16777216.f; }
void Mission::updateDust(float dt,float speed) {
    for(auto& p:dust) {p.age+=dt; p.position+=p.velocity*dt; p.velocity.y+=.10f*dt;}
    dust.erase(std::remove_if(dust.begin(),dust.end(),[](const Dust& p){return p.age>=p.life;}),dust.end());
    dustClock+=dt*std::abs(speed)*23.f;
    while(dustClock>=1.f) {
        dustClock-=1.f;
        const float side=random()>.5f?1.f:-1.f;
        vec3 pos=toWorld({side*.66f,.10f,-.75f+(random()-.5f)*.18f});
        vec3 vel{(random()-.5f)*.35f+.20f,.13f+random()*.24f,(random()-.5f)*.25f};
        dust.push_back({pos,vel,0,.60f+random()*.65f,.13f+random()*.12f});
    }
}
void Mission::update(float dt,float throttle,float steer) {
    if(dt<=0) return;
    if(demoStep>=0) {throttle=0; steer=0; advanceDemo(dt,throttle);}
    elapsed+=dt; phaseTime+=dt;
    float speed=0;
    if(phase==Phase::Ready || phase==Phase::Carry || phase==Phase::Done) {
        yaw+=steer*1.45f*dt;
        vec2 forward(std::sin(yaw),std::cos(yaw));
        const vec2 old=position;
        position=glm::clamp(position+forward*(1.45f*throttle*dt),vec2(-6.f),vec2(6.f));
        speed=glm::dot(position-old,forward)/dt;
        wheel+=(speed/.35f)*dt;
    }
    auto gripFrame=[&]() {
        Arm a=arm();
        return glm::rotate(glm::translate(base(),a.grip),a.angle,vec3(0,1,0));
    };
    if(attached) {
        rock=vec3(gripFrame()*glm::vec4(gripOffset,1));
        rockYaw=yaw+arm().angle+gripYawOffset;
    }
    if(stored) {
        rock=toWorld(vec3(0,1.045f,-.69f)+gripOffset);
        rockYaw=yaw+gripYawOffset;
    }
    switch(phase) {
    case Phase::Reach: if(phaseTime>=.90f) enter(Phase::Closing); break;
    case Phase::Closing:
        if(phaseTime>=.32f) {
            if(aligned()) {
                gripOffset=vec3(glm::inverse(gripFrame())*glm::vec4(rock,1));
                gripYawOffset=rockYaw-yaw-arm().angle;
                attached=true; enter(Phase::Lift);
            } else {missed=true; enter(Phase::Miss);}
        } break;
    case Phase::Lift: if(phaseTime>=.85f) enter(Phase::Carry); break;
    case Phase::Miss: if(phaseTime>=.80f) enter(Phase::Ready); break;
    case Phase::Swing: if(phaseTime>=1.65f) enter(Phase::Lower); break;
    case Phase::Lower: if(phaseTime>=.70f) {attached=false; stored=true;
        gripOffset=vec3(glm::inverse(base())*glm::vec4(rock,1))-vec3(0,1.045f,-.69f);
        gripYawOffset=rockYaw-yaw;
        enter(Phase::Open);} break;
    case Phase::Open: if(phaseTime>=.32f) enter(Phase::Return); break;
    case Phase::Return: if(phaseTime>=2.f) enter(Phase::Done); break;
    default: break;
    }
    updateDust(dt,speed);
}
}
