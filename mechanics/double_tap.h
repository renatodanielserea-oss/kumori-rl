#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Double tap: hit ball to backboard → read the bounce → aerial to follow up
class DoubleTap : public Mechanic {
public:
    DoubleTap(const Vec3& target_goal);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "DoubleTap"; }

private:
    Vec3 target_goal_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
    bool first_touch_done_ = false;
    Vec3 predicted_bounce_;
};

} // namespace kumori
