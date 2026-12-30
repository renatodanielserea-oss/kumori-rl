#include "strategy/strategy.h"
#include <cmath>
#include <algorithm>

namespace kumori {

Decision Strategy::decide(const GameState& state, const BallPrediction& prediction) {
    Decision decision;
    decision.style = current_style_;

    const auto& car = state.local_car;
    const auto& ball = state.ball;

    // Kickoff takes absolute priority
    if (state.is_kickoff) {
        decision.action = Action::Kickoff;
        decision.target = ball.position;
        decision.urgency = 1.f;
        decision.confidence = 1.f;
        return decision;
    }

    // Recovery if airborne and not in a mechanic
    if (!car.on_ground && car.position.z > 200.f) {
        float ball_dist = car.position.dist(ball.position);
        // Only recover if ball is far — otherwise we might be mid-aerial
        if (ball_dist > 800.f) {
            decision.action = Action::Recover;
            decision.urgency = 0.8f;
            decision.confidence = 0.9f;
            return decision;
        }
    }

    // Assess situation
    float def_urgency = defensive_urgency(state);
    float off_pressure = offensive_pressure(state);

    // CRITICAL DEFENSE: ball heading toward our goal fast
    if (def_urgency > 0.8f) {
        decision = {select_defense(state, prediction), {}, def_urgency, PlayStyle::Defensive, 0.9f};

        // Find intercept point
        for (auto& slice : prediction) {
            float arrive = PhysicsSim::estimate_arrival_time(car, slice.position, true);
            if (arrive <= slice.time + 0.1f) {
                decision.target = slice.position;
                break;
            }
        }
        return decision;
    }

    // Check if we should get boost
    if (should_go_for_boost(state) && def_urgency < 0.3f) {
        auto* pad = state.nearest_big_pad(car.position);
        if (pad) {
            decision.action = Action::GetBoost;
            decision.target = pad->position;
            decision.urgency = 0.3f;
            decision.confidence = 0.7f;
            return decision;
        }
    }

    // Dribble opportunity
    if (ball_is_dribblable(state) && off_pressure > 0.4f) {
        // Decide between dribble → flick or just carrying
        float opponent_dist = state.nearest_opponent().position.dist(ball.position);
        if (opponent_dist < 1500.f) {
            // Opponent close — go for flick
            decision.action = Action::FlickShot;
            decision.target = state.their_goal.center;
            decision.urgency = 0.7f;
            decision.confidence = 0.7f;
        } else {
            decision.action = Action::Dribble;
            decision.target = state.their_goal.center;
            decision.urgency = 0.5f;
            decision.confidence = 0.8f;
        }
        return decision;
    }

    // Offensive plays
    if (off_pressure > 0.5f && state.we_are_closer_to_ball()) {
        decision.action = select_attack(state, prediction);
        decision.urgency = off_pressure;
        decision.confidence = 0.7f;

        auto intercept = PhysicsSim::find_intercept(car, prediction, true);
        decision.target = intercept.position;
        return decision;
    }

    // 50/50 challenge
    if (should_challenge(state)) {
        decision.action = Action::Challenge;
        decision.target = ball.position;
        decision.urgency = 0.6f;
        decision.confidence = 0.6f;
        return decision;
    }

    // Shadow defense when unsure
    if (def_urgency > 0.3f) {
        decision.action = Action::Shadow;
        decision.target = shadow_position(state);
        decision.urgency = def_urgency;
        decision.confidence = 0.8f;
        return decision;
    }

    // Default: rotate to good position
    decision.action = Action::Rotate;
    decision.target = off_pressure > def_urgency ? ideal_offensive_position(state)
                                                  : ideal_defensive_position(state);
    decision.urgency = 0.3f;
    decision.confidence = 0.6f;

    return decision;
}

float Strategy::offensive_pressure(const GameState& state) const {
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    // How much we're pushing forward
    float ball_progress = 0.f;
    float field_len = rl::FIELD_HALF_Y * 2.f;

    // Ball position relative to goals (0 = our goal, 1 = their goal)
    float our_goal_y = state.our_goal.center.y;
    float their_goal_y = state.their_goal.center.y;
    ball_progress = (ball.position.y - our_goal_y) / (their_goal_y - our_goal_y);
    ball_progress = std::clamp(ball_progress, 0.f, 1.f);

    // Ball velocity toward their goal
    float vel_toward = ball.velocity.dot(state.their_goal.direction);
    float vel_factor = std::clamp(vel_toward / 2000.f, -0.3f, 0.3f);

    // Our distance to ball vs opponent distance
    float our_dist = car.position.dist(ball.position);
    float opp_dist = state.nearest_opponent_to_ball().position.dist(ball.position);
    float dist_advantage = std::clamp((opp_dist - our_dist) / 2000.f, -0.3f, 0.3f);

    // Boost factor
    float boost_factor = std::clamp(car.boost / 100.f * 0.1f, 0.f, 0.1f);

    return std::clamp(ball_progress * 0.5f + vel_factor + dist_advantage + boost_factor, 0.f, 1.f);
}

float Strategy::defensive_urgency(const GameState& state) const {
    const auto& ball = state.ball;

    // Ball heading toward our goal
    float vel_toward_goal = -ball.velocity.dot(state.our_goal.direction);
    float speed_urgency = std::clamp(vel_toward_goal / 3000.f, 0.f, 0.5f);

    // Ball distance to our goal
    float goal_dist = ball.position.dist(state.our_goal.center);
    float dist_urgency = std::clamp(1.f - goal_dist / (rl::FIELD_HALF_Y * 2.f), 0.f, 0.5f);

    // Opponent with ball near our goal
    auto nearest_opp = state.nearest_opponent_to_ball();
    float opp_to_ball = nearest_opp.position.dist(ball.position);
    float opp_to_our_goal = nearest_opp.position.dist(state.our_goal.center);
    float opp_threat = 0.f;
    if (opp_to_ball < 500.f && opp_to_our_goal < 4000.f) {
        opp_threat = 0.3f;
    }

    return std::clamp(speed_urgency + dist_urgency + opp_threat, 0.f, 1.f);
}

bool Strategy::should_challenge(const GameState& state) const {
    const auto& car = state.local_car;
    const auto& ball = state.ball;
    auto nearest_opp = state.nearest_opponent_to_ball();

    float our_dist = car.position.dist(ball.position);
    float opp_dist = nearest_opp.position.dist(ball.position);

    // Challenge if we're close and opponent is on ball
    if (opp_dist < 300.f && our_dist < 1000.f) return true;

    // Don't challenge if we're way further
    if (our_dist > opp_dist * 1.5f) return false;

    // Challenge if ball is in mid-field and we're roughly even distance
    bool midfield = std::abs(ball.position.y) < 2000.f;
    return midfield && std::abs(our_dist - opp_dist) < 500.f;
}

bool Strategy::can_shoot(const GameState& state, const BallPrediction& prediction) const {
    const auto& car = state.local_car;

    for (auto& slice : prediction) {
        if (slice.time > 3.f) break;

        float arrive = PhysicsSim::estimate_arrival_time(car, slice.position, true);
        if (arrive > slice.time + 0.1f) continue;

        // Check if we'd have a shot on goal from this position
        Vec3 to_goal = state.their_goal.center - slice.position;
        float angle = angle_between(to_goal, state.their_goal.direction);
        if (angle < 0.8f) return true;
    }
    return false;
}

bool Strategy::ball_is_dribblable(const GameState& state) const {
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    if (!car.on_ground) return false;

    Vec3 diff = ball.position - car.position;
    return diff.z > 80.f && diff.z < 250.f && diff.flat().length() < 150.f
           && ball.velocity.length() < 1500.f;
}

bool Strategy::should_go_for_boost(const GameState& state) const {
    const auto& car = state.local_car;
    if (car.boost > 40.f) return false;

    auto* pad = state.nearest_big_pad(car.position);
    if (!pad) return false;

    float pad_dist = pad->position.dist(car.position);
    float ball_dist = car.position.dist(state.ball.position);

    // Only go for boost if pad is reasonably close and ball isn't urgent
    return pad_dist < 2000.f && ball_dist > 2000.f;
}

bool Strategy::is_in_goal_danger(const GameState& state) const {
    const auto& ball = state.ball;
    float goal_dist = ball.position.dist(state.our_goal.center);
    return goal_dist < 2000.f && ball.velocity.dot(state.our_goal.direction) < -500.f;
}

Action Strategy::select_attack(const GameState& state, const BallPrediction& prediction) {
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    auto intercept = PhysicsSim::find_intercept(car, prediction, true);

    // High ball = aerial
    if (intercept.position.z > 500.f) {
        // Very high + we have boost = consider ceiling shot or flip reset
        if (intercept.position.z > 1000.f && car.boost > 50.f) {
            // Flip reset if ball is floating
            if (intercept.position.z > 1200.f && ball.velocity.z > -200.f) {
                return Action::FlipResetShot;
            }
            // Backboard opportunity
            float to_wall = std::abs(state.their_goal.center.y - intercept.position.y);
            if (to_wall < 2000.f) {
                return Action::DoubleTap;
            }
            return Action::CeilingShot;
        }
        return Action::AerialShot;
    }

    // Ball on ground, we can dribble
    if (ball_is_dribblable(state)) {
        return Action::Dribble;
    }

    return Action::Attack;
}

Action Strategy::select_defense(const GameState& state, const BallPrediction& prediction) {
    const auto& car = state.local_car;

    auto intercept = PhysicsSim::find_intercept(car, prediction, true);

    if (intercept.position.z > 400.f) {
        return Action::AerialClear;
    }
    return Action::Defend;
}

Vec3 Strategy::ideal_defensive_position(const GameState& state) const {
    // Roughly between ball and our goal, offset back
    Vec3 goal = state.our_goal.center;
    Vec3 ball = state.ball.position;

    Vec3 midpoint = (goal + ball) * 0.5f;
    // Bias toward goal
    midpoint = midpoint.lerp(goal, 0.3f);
    midpoint.z = 17.f; // ground level

    return midpoint;
}

Vec3 Strategy::ideal_offensive_position(const GameState& state) const {
    Vec3 ball = state.ball.position;
    Vec3 their_goal = state.their_goal.center;

    // Position between ball and their goal, slightly to the side
    Vec3 midpoint = ball.lerp(their_goal, 0.3f);
    midpoint.z = 17.f;

    return midpoint;
}

Vec3 Strategy::shadow_position(const GameState& state) const {
    // Shadow: stay between ball and our goal, matching ball's X position
    Vec3 goal = state.our_goal.center;
    Vec3 ball = state.ball.position;

    float shadow_y = goal.y + (ball.y - goal.y) * 0.3f;
    Vec3 shadow = {ball.position.x * 0.7f, shadow_y, 17.f};

    // Clamp to field
    shadow.x = std::clamp(shadow.x, -rl::FIELD_HALF_X + 500.f, rl::FIELD_HALF_X - 500.f);

    return shadow;
}

} // namespace kumori
