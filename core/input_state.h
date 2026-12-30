#pragma once
#include <cmath>
#include <algorithm>

namespace kumori {

struct ControllerInput {
    float throttle  = 0.f; // -1 to 1
    float steer     = 0.f; // -1 to 1
    float pitch     = 0.f; // -1 to 1
    float yaw       = 0.f; // -1 to 1
    float roll      = 0.f; // -1 to 1
    bool  jump      = false;
    bool  boost     = false;
    bool  handbrake = false;

    void clamp() {
        throttle  = std::clamp(throttle, -1.f, 1.f);
        steer     = std::clamp(steer, -1.f, 1.f);
        pitch     = std::clamp(pitch, -1.f, 1.f);
        yaw       = std::clamp(yaw, -1.f, 1.f);
        roll      = std::clamp(roll, -1.f, 1.f);
    }

    static ControllerInput idle() { return {}; }

    static ControllerInput forward_drive() {
        ControllerInput c;
        c.throttle = 1.f;
        return c;
    }

    static ControllerInput forward_boost() {
        ControllerInput c;
        c.throttle = 1.f;
        c.boost = true;
        return c;
    }
};

} // namespace kumori
