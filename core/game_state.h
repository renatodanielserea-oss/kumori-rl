#pragma once
#include "math/vec.h"
#include "math/constants.h"
#include <array>
#include <vector>

namespace kumori {

struct BallState {
    Vec3 position;
    Vec3 velocity;
    Vec3 angular_velocity;
    float radius = rl::BALL_RADIUS;
};

struct CarState {
    Vec3 position;
    Vec3 velocity;
    Vec3 angular_velocity;
    Rotator rotation;
    Mat3 orientation;
    float boost       = 0.f;
    bool on_ground    = false;
    bool has_jumped   = false;
    bool has_dodged   = false;
    bool has_flip     = false; // can still dodge (flip reset, within time)
    bool is_demolished = false;
    bool supersonic   = false;
    float time_since_jump = 0.f;
    int team          = 0; // 0 = blue, 1 = orange

    Vec3 forward() const { return orientation.forward; }
    Vec3 up() const { return orientation.up; }
    Vec3 right() const { return orientation.right; }
    float speed() const { return velocity.length(); }
    float ground_speed() const { return velocity.flat().length(); }
};

struct BoostPad {
    Vec3 position;
    bool is_big      = false;
    bool is_active   = true;
    float timer       = 0.f; // time until respawn
};

struct GoalInfo {
    Vec3 center;
    Vec3 direction; // direction ball must travel to score
    int team;
};

struct GameState {
    BallState ball;
    CarState local_car;              // our car
    std::vector<CarState> teammates; // excluding us
    std::vector<CarState> opponents;
    std::vector<BoostPad> boost_pads;
    GoalInfo our_goal;
    GoalInfo their_goal;
    float game_time    = 0.f;
    float delta_time   = rl::TICK_DT;
    bool is_kickoff    = false;
    bool is_overtime   = false;
    int our_score      = 0;
    int their_score    = 0;

    CarState nearest_opponent() const {
        const CarState* nearest = nullptr;
        float best = 1e9f;
        for (auto& opp : opponents) {
            if (opp.is_demolished) continue;
            float d = opp.position.dist(local_car.position);
            if (d < best) { best = d; nearest = &opp; }
        }
        return nearest ? *nearest : CarState{};
    }

    CarState nearest_opponent_to_ball() const {
        const CarState* nearest = nullptr;
        float best = 1e9f;
        for (auto& opp : opponents) {
            if (opp.is_demolished) continue;
            float d = opp.position.dist(ball.position);
            if (d < best) { best = d; nearest = &opp; }
        }
        return nearest ? *nearest : CarState{};
    }

    bool we_are_closer_to_ball() const {
        float our_dist = local_car.position.dist(ball.position);
        for (auto& opp : opponents) {
            if (!opp.is_demolished && opp.position.dist(ball.position) < our_dist)
                return false;
        }
        return true;
    }

    const BoostPad* nearest_big_pad(const Vec3& pos) const {
        const BoostPad* best = nullptr;
        float best_dist = 1e9f;
        for (auto& pad : boost_pads) {
            if (!pad.is_big || !pad.is_active) continue;
            float d = pad.position.dist(pos);
            if (d < best_dist) { best_dist = d; best = &pad; }
        }
        return best;
    }

    const BoostPad* nearest_small_pad(const Vec3& pos, const Vec3& direction) const {
        const BoostPad* best = nullptr;
        float best_score = -1e9f;
        for (auto& pad : boost_pads) {
            if (pad.is_big || !pad.is_active) continue;
            Vec3 to_pad = (pad.position - pos).normalized();
            float alignment = to_pad.dot(direction.normalized());
            if (alignment < 0.3f) continue;
            float d = pad.position.dist(pos);
            float score = alignment - d * 0.001f;
            if (score > best_score) { best_score = score; best = &pad; }
        }
        return best;
    }
};

} // namespace kumori
