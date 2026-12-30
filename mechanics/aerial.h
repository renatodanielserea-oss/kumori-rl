#pragma once
#include "mechanics/mechanic.h"
#include "core/physics.h"

namespace kumori {

class Aerial : public Mechanic {
public:
    Aerial(const Vec3& target, float arrival_time, bool double_jump = true);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "Aerial"; }

private:
    Vec3 target_;
    float arrival_time_;
    bool double_jump_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    bool jumped_ = false;
    bool double_jumped_ = false;
    float jump_timer_ = 0.f;

    ControllerInput aim_at(const CarState& car, const Vec3& direction);
    Vec3 needed_acceleration(const CarState& car, float time_remaining);
};

// Fast aerial: jump → tilt back + boost → second jump for max height quickly
class FastAerial : public Mechanic {
public:
    FastAerial(const Vec3& target, float arrival_time);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "FastAerial"; }

private:
    Vec3 target_;
    float arrival_time_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0; // 0=jump, 1=hold+tilt, 2=dodge, 3=fly
    float phase_timer_ = 0.f;
};

} // namespace kumori
