#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Speed flip: diagonal dodge cancel → barrel roll recovery
// Fastest way to build speed from standstill or low speed
class SpeedFlip : public Mechanic {
public:
    enum class Direction { Left, Right };

    SpeedFlip(Direction dir = Direction::Left);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "SpeedFlip"; }

private:
    Direction dir_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;

    // Phase 0: Jump (0.08s hold)
    // Phase 1: Release jump, wait 1 frame
    // Phase 2: Diagonal dodge (forward + left/right)
    // Phase 3: Flip cancel (hold pitch forward to cancel backflip component)
    // Phase 4: Barrel roll to land wheels down
    // Phase 5: Done
};

} // namespace kumori
