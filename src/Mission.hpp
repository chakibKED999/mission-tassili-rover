#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace tassili {
using glm::vec2;
using glm::vec3;
using glm::mat4;
constexpr float pi = 3.14159265f;

enum class Phase { Ready, Reach, Closing, Lift, Miss, Carry, Swing, Lower, Open, Return, Done };
struct Arm {
    vec3 shoulder, elbow, wrist, grip;
    float aperture, angle;
};
struct Dust {
    vec3 position, velocity;
    float age, life, size;
};
struct Mission {
    vec2 position{0.f, -1.10f};  // x, z on the flat collection area
    float yaw = 0, wheel = 0, phaseTime = 0, elapsed = 0, dustClock = 0;
    Phase phase = Phase::Ready;
    bool attached = false, stored = false, missed = false;
    vec3 rock{0.f, .185f, 2.36f}, gripOffset{0.f};
    float rockYaw=0, gripYawOffset=0;
    std::vector<Dust> dust;
    unsigned seed = 4319;
    int demoStep = -1;
    float demoWait = 0;

    Arm arm() const;
    mat4 base() const;
    vec3 toWorld(vec3 local) const;
    vec3 pickup() const;
    float error() const;
    bool aligned() const;
    void action();
    void startDemo();
    void update(float dt, float throttle = 0, float steer = 0);
private:
    void enter(Phase newPhase);
    void advanceDemo(float dt, float& throttle);
    void updateDust(float dt, float speed);
    float random();
};
}
