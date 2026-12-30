#pragma once
#include "core/game_state.h"
#include "core/input_state.h"
#include "core/physics.h"
#include "mechanics/mechanic.h"
#include <memory>

namespace kumori {

enum class PlayStyle {
    Aggressive,  // Push ball, take shots, challenge early
    Neutral,     // Balanced play
    Defensive,   // Rotate back, clear ball, wait for opportunities
};

enum class Action {
    Kickoff,
    Attack,         // Go for ball offensively
    AerialShot,     // Aerial toward ball for a shot
    Dribble,        // Pick up ball and carry
    FlickShot,      // Flick from dribble
    CeilingShot,    // Go for ceiling shot
    DoubleTap,      // Backboard play
    FlipResetShot,  // Flip reset attempt
    Defend,         // Clear the ball
    AerialClear,    // Aerial defensive clear
    Rotate,         // Rotate to position
    GetBoost,       // Drive to boost pad
    Shadow,         // Shadow defense (follow ball from defensive position)
    Challenge,      // Challenge opponent on ball (50/50)
    Recover,        // Land and recover
    Wait,           // Hold position
};

struct Decision {
    Action action;
    Vec3 target;
    float urgency;      // 0-1, how immediately this needs to happen
    PlayStyle style;
    float confidence;   // 0-1, how sure we are about this decision
};

class Strategy {
public:
    Decision decide(const GameState& state, const BallPrediction& prediction);

private:
    // Situation assessment
    float offensive_pressure(const GameState& state) const;
    float defensive_urgency(const GameState& state) const;
    bool should_challenge(const GameState& state) const;
    bool can_shoot(const GameState& state, const BallPrediction& prediction) const;
    bool ball_is_dribblable(const GameState& state) const;
    bool should_go_for_boost(const GameState& state) const;
    bool is_in_goal_danger(const GameState& state) const;

    // Mechanic selection for attacks
    Action select_attack(const GameState& state, const BallPrediction& prediction);
    Action select_defense(const GameState& state, const BallPrediction& prediction);

    // Positioning
    Vec3 ideal_defensive_position(const GameState& state) const;
    Vec3 ideal_offensive_position(const GameState& state) const;
    Vec3 shadow_position(const GameState& state) const;

    PlayStyle current_style_ = PlayStyle::Neutral;
    Action last_action_ = Action::Wait;
};

} // namespace kumori
