#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Recovery: land smoothly after any aerial/wall interaction
class Recovery : public Mechanic {
public:
    Recovery();

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "Recovery"; }

private:
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    bool wave_dashed_ = false;
};

} // namespace kumori
