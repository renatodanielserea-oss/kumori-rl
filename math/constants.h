#pragma once

namespace kumori {

// RL uses Unreal Units (uu). 1 uu ≈ 1 cm.
namespace rl {
    // Gravity
    constexpr float GRAVITY = -650.f; // uu/s² (Z-down)

    // Ball
    constexpr float BALL_RADIUS        = 92.75f;
    constexpr float BALL_MAX_SPEED     = 6000.f;
    constexpr float BALL_RESTITUTION   = 0.6f;
    constexpr float BALL_DRAG          = 0.0305f;
    constexpr float BALL_MASS          = 30.f;

    // Car
    constexpr float CAR_MAX_SPEED      = 2300.f;
    constexpr float CAR_BOOST_ACCEL    = 991.667f;
    constexpr float CAR_THROTTLE_ACCEL = 1600.f; // at 0 speed, drops with speed
    constexpr float CAR_BRAKE_DECEL    = 3500.f;
    constexpr float CAR_COAST_DECEL    = 525.f;
    constexpr float SUPERSONIC_SPEED   = 2200.f;
    constexpr float MAX_ANGULAR_VEL    = 5.5f; // rad/s

    // Jump
    constexpr float JUMP_IMPULSE       = 291.667f;
    constexpr float JUMP_HOLD_FORCE    = 1458.333f;
    constexpr float JUMP_MAX_HOLD_TIME = 0.2f;
    constexpr float DODGE_IMPULSE      = 500.f;
    constexpr float DODGE_TORQUE_TIME  = 0.65f;
    constexpr float MAX_DODGE_TIME     = 1.5f; // seconds after first jump to dodge
    constexpr float DODGE_DEADZONE     = 0.5f;

    // Boost
    constexpr float BOOST_PER_SECOND   = 33.3f; // boost consumed per second
    constexpr float BOOST_MAX          = 100.f;
    constexpr float BIG_PAD_AMOUNT     = 100.f;
    constexpr float SMALL_PAD_AMOUNT   = 12.f;
    constexpr float BIG_PAD_COOLDOWN   = 10.f;
    constexpr float SMALL_PAD_COOLDOWN = 4.f;

    // Field (half-lengths from center)
    constexpr float FIELD_HALF_X = 4096.f;
    constexpr float FIELD_HALF_Y = 5120.f;
    constexpr float FIELD_HEIGHT = 2044.f;

    // Goals
    constexpr float GOAL_HALF_WIDTH  = 892.755f;
    constexpr float GOAL_HEIGHT      = 642.775f;
    constexpr float GOAL_DEPTH       = 880.f;

    // Hitbox (Octane)
    constexpr float OCTANE_LENGTH = 118.01f;
    constexpr float OCTANE_WIDTH  = 84.20f;
    constexpr float OCTANE_HEIGHT = 36.16f;
    constexpr float OCTANE_OFFSET_Z = 17.05f; // center offset from ground

    // Tick
    constexpr float TICK_RATE  = 120.f;
    constexpr float TICK_DT    = 1.f / TICK_RATE;

    // Misc
    constexpr float WALL_STICK_SPEED = 100.f; // min speed to stay on wall
    constexpr float CEILING_Z = FIELD_HEIGHT;
}

} // namespace kumori
