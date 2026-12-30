#pragma once
#include "mechanics/mechanic.h"
#include "core/physics.h"

namespace kumori {

// Flip reset: aerial to ball → touch all 4 wheels on ball → dodge with regained flip
class FlipReset : public Mechanic {
public:
    FlipReset(const Vec3& shot_target);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "FlipReset"; }

private:
    Vec3 shot_target_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
    bool got_reset_ = false;

    // Phase 0: Aerial toward underside of ball
    // Phase 1: Orient wheels toward ball (car upside-down approach)
    // Phase 2: Touch ball with wheels → flip reset gained
    // Phase 3: Use flip toward target
};

} // namespace kumori
