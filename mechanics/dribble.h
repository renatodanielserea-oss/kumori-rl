#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Carry ball on top of car and steer toward target
class Dribble : public Mechanic {
public:
    Dribble(const Vec3& target);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "Dribble"; }

    void set_target(const Vec3& t) { target_ = t; }
    bool ball_on_car(const GameState& state) const;

private:
    Vec3 target_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    float lost_ball_timer_ = 0.f;
};

} // namespace kumori
