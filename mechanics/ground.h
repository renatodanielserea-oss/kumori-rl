#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

// Drive on ground toward a target, with powerslide for sharp turns
class GroundDrive : public Mechanic {
public:
    GroundDrive(const Vec3& target, float speed = rl::CAR_MAX_SPEED, bool allow_boost = true);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "GroundDrive"; }

    void set_target(const Vec3& t) { target_ = t; }

private:
    Vec3 target_;
    float desired_speed_;
    bool allow_boost_;
    MechanicState state_ = MechanicState::Running;
};

// Drive to a specific point and stop
class DriveTo : public Mechanic {
public:
    DriveTo(const Vec3& target, bool allow_boost = true);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "DriveTo"; }

private:
    Vec3 target_;
    bool allow_boost_;
    MechanicState state_ = MechanicState::Running;
};

} // namespace kumori
