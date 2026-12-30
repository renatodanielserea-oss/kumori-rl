#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

enum class FlickType {
    Front,       // Simple front flip flick
    FortyFive,   // 45-degree flick (diagonal)
    Musty,       // Musty flick: tilt forward → backflip
    Breezi,      // Breezi: tornado spin → flick
};

// Flicks require the ball to be on top of the car (dribbling)
class Flick : public Mechanic {
public:
    Flick(FlickType type, const Vec3& target);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "Flick"; }

private:
    FlickType type_;
    Vec3 target_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;

    ControllerInput front_flick(const GameState& state);
    ControllerInput forty_five_flick(const GameState& state);
    ControllerInput musty_flick(const GameState& state);
    ControllerInput breezi_flick(const GameState& state);
};

} // namespace kumori
