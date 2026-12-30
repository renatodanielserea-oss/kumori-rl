#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Wave dash: jump near ground → tilt nose up → dodge into ground → land with extra speed
class WaveDash : public Mechanic {
public:
    WaveDash(const Vec3& direction);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "WaveDash"; }

private:
    Vec3 direction_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
};

} // namespace kumori
