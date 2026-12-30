#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Half flip: backflip → cancel → air roll 180° to face opposite direction quickly
class HalfFlip : public Mechanic {
public:
    HalfFlip();

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "HalfFlip"; }

private:
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
};

} // namespace kumori
