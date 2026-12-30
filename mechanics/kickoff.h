#pragma once
#include "mechanics/mechanic.h"

namespace kumori {

enum class KickoffPosition {
    DiagonalLeft,
    DiagonalRight,
    OffCenterLeft,
    OffCenterRight,
    FarBack
};

// SSL kickoff: speed flip kickoff for all positions
class Kickoff : public Mechanic {
public:
    Kickoff(KickoffPosition pos);

    ControllerInput step(const GameState& state, float dt) override;
    MechanicState status() const override { return state_; }
    const char* name() const override { return "Kickoff"; }

    static KickoffPosition detect_position(const Vec3& car_pos, int team);

private:
    KickoffPosition pos_;
    MechanicState state_ = MechanicState::Running;
    float elapsed_ = 0.f;
    int phase_ = 0;
    float phase_timer_ = 0.f;
};

} // namespace kumori
