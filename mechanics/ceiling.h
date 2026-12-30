#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Ceiling shot: drive up wall → onto ceiling → fall off → dodge into ball
class CeilingShot : public Mechanic {
public:
    CeilingShot(const Vec3& shot_target);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "CeilingShot"; }

private:
    Vec3 shot_target_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
    // Phase 0: Drive up wall
    // Phase 1: Transition to ceiling
    // Phase 2: Drive along ceiling
    // Phase 3: Fall off ceiling (preserves flip)
    // Phase 4: Aerial + dodge into ball
};

} // namespace kumori
