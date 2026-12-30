#include "core/bot.h"
#include "mechanics/aerial.h"
#include "mechanics/ground.h"
#include "mechanics/speed_flip.h"
#include "mechanics/wave_dash.h"
#include "mechanics/half_flip.h"
#include "mechanics/flip_reset.h"
#include "mechanics/flick.h"
#include "mechanics/dribble.h"
#include "mechanics/ceiling.h"
#include "mechanics/double_tap.h"
#include "mechanics/recovery.h"
#include "mechanics/kickoff.h"
#include <thread>
#include <cstdio>

namespace kumori {

Bot::Bot() {}
Bot::~Bot() { stop(); }

bool Bot::start() {
    printf("[kumori] attaching to RocketLeague.exe...\n");
    if (!reader_.attach("RocketLeague.exe")) {
        printf("[kumori] failed to attach — is the game running?\n");
        return false;
    }
    printf("[kumori] attached to process\n");

    printf("[kumori] initializing virtual controller...\n");
    if (!controller_.initialize()) {
        printf("[kumori] failed to init ViGEmBus controller — is ViGEmBus installed?\n");
        reader_.detach();
        return false;
    }
    printf("[kumori] virtual Xbox controller connected\n");

    humanizer_ = Humanizer(config_.humanization);

    // Sync initial overlay settings from config
    overlay_.settings().enable_aerials       = config_.enable_aerials;
    overlay_.settings().enable_flip_resets    = config_.enable_flip_resets;
    overlay_.settings().enable_ceiling_shots  = config_.enable_ceiling_shots;
    overlay_.settings().enable_double_taps    = config_.enable_double_taps;
    overlay_.settings().enable_dribble        = config_.enable_dribble;
    overlay_.settings().enable_flicks         = config_.enable_flicks;
    overlay_.settings().enable_speed_flips    = config_.enable_speed_flips;
    overlay_.settings().enable_wave_dashes    = config_.enable_wave_dashes;
    overlay_.settings().enable_half_flips     = config_.enable_half_flips;
    overlay_.settings().aggression            = config_.aggression;
    overlay_.settings().reaction_time_base    = config_.humanization.reaction_time_base;
    overlay_.settings().reaction_time_var     = config_.humanization.reaction_time_var;
    overlay_.settings().input_noise           = config_.humanization.input_noise;
    overlay_.settings().steer_smoothing       = config_.humanization.steer_smoothing;
    overlay_.settings().mistake_chance         = config_.humanization.mistake_chance;
    overlay_.settings().whiff_chance           = config_.humanization.whiff_chance;
    overlay_.settings().boost_waste_chance     = config_.humanization.boost_waste_chance;
    overlay_.settings().enable_whiffs          = config_.humanization.enable_whiffs;

    overlay_.set_settings_callback([this](const OverlaySettings& s) {
        config_.enable_aerials       = s.enable_aerials;
        config_.enable_flip_resets   = s.enable_flip_resets;
        config_.enable_ceiling_shots = s.enable_ceiling_shots;
        config_.enable_double_taps   = s.enable_double_taps;
        config_.enable_dribble       = s.enable_dribble;
        config_.enable_flicks        = s.enable_flicks;
        config_.enable_speed_flips   = s.enable_speed_flips;
        config_.enable_wave_dashes   = s.enable_wave_dashes;
        config_.enable_half_flips    = s.enable_half_flips;
        config_.aggression           = s.aggression;
        config_.humanization.reaction_time_base  = s.reaction_time_base;
        config_.humanization.reaction_time_var   = s.reaction_time_var;
        config_.humanization.input_noise         = s.input_noise;
        config_.humanization.steer_smoothing     = s.steer_smoothing;
        config_.humanization.mistake_chance       = s.mistake_chance;
        config_.humanization.whiff_chance         = s.whiff_chance;
        config_.humanization.boost_waste_chance   = s.boost_waste_chance;
        config_.humanization.enable_whiffs        = s.enable_whiffs;
        humanizer_.set_config(config_.humanization);
    });

    if (!overlay_.initialize()) {
        printf("[kumori] warning: overlay failed to init (non-fatal)\n");
    }

    running_ = true;
    last_tick_ = std::chrono::high_resolution_clock::now();

    printf("[kumori] bot started — press Ctrl+C to stop\n");
    return true;
}

void Bot::stop() {
    running_ = false;
    overlay_.shutdown();
    controller_.release();
    controller_.shutdown();
    reader_.detach();
    printf("[kumori] bot stopped\n");
}

void Bot::tick() {
    auto now = std::chrono::high_resolution_clock::now();
    float dt = std::chrono::duration<float>(now - last_tick_).count();
    last_tick_ = now;

    // Don't tick faster than game tick rate
    if (dt < rl::TICK_DT * 0.5f) return;

    // Read game state
    if (!reader_.read_game_state(state_)) {
        // Lost connection or game state unreadable
        if (!reader_.is_attached()) {
            printf("[kumori] lost connection to game\n");
            running_ = false;
        }
        return;
    }

    state_.delta_time = dt;

    // Predict ball trajectory
    prediction_ = PhysicsSim::predict_ball(state_.ball, 4.f);

    // Get strategic decision
    last_decision_ = strategy_.decide(state_, prediction_);

    // Execute the decision
    ControllerInput raw_input = execute(last_decision_);

    // Humanize the input
    ControllerInput final_input = humanizer_.humanize(raw_input, state_, dt);

    // Send to virtual controller
    controller_.send(final_input);

    // Update overlay + hotkeys
    overlay_.process_messages();
    if (GetAsyncKeyState(VK_INSERT) & 1) {
        overlay_.toggle_visibility();
    }
    if (GetAsyncKeyState(VK_HOME) & 1) {
        overlay_.toggle_interactable();
    }
    if (GetAsyncKeyState(VK_END) & 1) {
        printf("[kumori] emergency stop\n");
        running_ = false;
        return;
    }

    OverlayState os;
    os.current_action = last_decision_.action;
    os.urgency        = last_decision_.urgency;
    os.confidence     = last_decision_.confidence;
    os.boost          = state_.local_car.boost;
    os.speed          = state_.local_car.velocity.length();
    os.ball_dist      = state_.local_car.position.dist(state_.ball.position);
    os.on_ground      = state_.local_car.on_ground;
    os.has_flip        = state_.local_car.has_flip;
    os.supersonic     = state_.local_car.supersonic;
    os.mechanic_name  = active_mechanic_ ? active_mechanic_->name() : "None";
    os.reaction_ms    = config_.humanization.reaction_time_mean * 1000.f;
    os.our_score      = state_.our_score;
    os.their_score    = state_.their_score;
    os.game_time      = state_.game_time;
    os.is_kickoff     = state_.is_kickoff;
    os.input          = final_input;
    overlay_.render(os);
}

void Bot::run() {
    while (running_) {
        tick();

        // Sleep to match ~120hz tick rate
        auto now = std::chrono::high_resolution_clock::now();
        float elapsed = std::chrono::duration<float>(now - last_tick_).count();
        float sleep_time = rl::TICK_DT - elapsed;
        if (sleep_time > 0.001f) {
            std::this_thread::sleep_for(
                std::chrono::microseconds(static_cast<int>(sleep_time * 1000000.f)));
        }
    }
}

ControllerInput Bot::execute(const Decision& decision) {
    // If we have an active mechanic, let it run until it finishes
    if (active_mechanic_) {
        auto input = active_mechanic_->step(state_, state_.delta_time);
        auto status = active_mechanic_->status();

        if (status == MechanicState::Running) {
            return input;
        }
        // Mechanic finished or failed — will create new one below
        active_mechanic_.reset();
    }

    // Check if decision changed or we need a new mechanic
    if (decision.action != current_action_ || !active_mechanic_) {
        current_action_ = decision.action;
        active_mechanic_ = create_mechanic(decision);
    }

    if (active_mechanic_) {
        return active_mechanic_->step(state_, state_.delta_time);
    }

    // Fallback: simple drive toward target
    Vec3 to_target = (decision.target - state_.local_car.position).flat().normalized();
    Vec3 car_fwd = state_.local_car.forward().flat().normalized();
    float cross_z = car_fwd.x * to_target.y - car_fwd.y * to_target.x;

    ControllerInput fallback;
    fallback.throttle = 1.f;
    fallback.steer = std::clamp(cross_z * 3.f, -1.f, 1.f);
    return fallback;
}

std::unique_ptr<Mechanic> Bot::create_mechanic(const Decision& decision) {
    const auto& car = state_.local_car;
    const auto& ball = state_.ball;

    switch (decision.action) {
    case Action::Kickoff: {
        auto pos = Kickoff::detect_position(car.position, car.team);
        return std::make_unique<Kickoff>(pos);
    }

    case Action::Attack: {
        // Ground hit: drive to ball and hit toward goal
        return std::make_unique<GroundDrive>(decision.target, rl::CAR_MAX_SPEED, true);
    }

    case Action::AerialShot: {
        if (!config_.enable_aerials) {
            return std::make_unique<GroundDrive>(decision.target);
        }
        float arrive_time = PhysicsSim::aerial_time(car, decision.target);
        // Use fast aerial for high targets
        if (decision.target.z > 800.f) {
            return std::make_unique<FastAerial>(decision.target, arrive_time);
        }
        return std::make_unique<Aerial>(decision.target, arrive_time);
    }

    case Action::FlipResetShot: {
        if (!config_.enable_flip_resets) {
            float arrive = PhysicsSim::aerial_time(car, decision.target);
            return std::make_unique<Aerial>(decision.target, arrive);
        }
        return std::make_unique<FlipReset>(state_.their_goal.center);
    }

    case Action::CeilingShot: {
        if (!config_.enable_ceiling_shots) {
            return std::make_unique<GroundDrive>(decision.target);
        }
        return std::make_unique<CeilingShot>(state_.their_goal.center);
    }

    case Action::DoubleTap: {
        if (!config_.enable_double_taps) {
            float arrive = PhysicsSim::aerial_time(car, decision.target);
            return std::make_unique<Aerial>(decision.target, arrive);
        }
        return std::make_unique<DoubleTap>(state_.their_goal.center);
    }

    case Action::Dribble: {
        if (!config_.enable_dribble) {
            return std::make_unique<GroundDrive>(decision.target);
        }
        return std::make_unique<Dribble>(state_.their_goal.center);
    }

    case Action::FlickShot: {
        if (!config_.enable_flicks) {
            return std::make_unique<GroundDrive>(decision.target);
        }
        // Choose flick type based on situation
        float opp_dist = state_.nearest_opponent().position.dist(ball.position);
        FlickType type = FlickType::Front;
        if (opp_dist < 1000.f) {
            type = FlickType::Musty; // musty is harder to read
        } else if (opp_dist < 2000.f) {
            type = FlickType::FortyFive;
        }
        return std::make_unique<Flick>(type, state_.their_goal.center);
    }

    case Action::Defend:
    case Action::AerialClear: {
        // Clear: hit ball away from our goal
        Vec3 clear_target = state_.their_goal.center; // hit it their way
        if (decision.action == Action::AerialClear && decision.target.z > 400.f) {
            float arrive = PhysicsSim::aerial_time(car, decision.target);
            return std::make_unique<FastAerial>(decision.target, arrive);
        }
        return std::make_unique<GroundDrive>(decision.target, rl::CAR_MAX_SPEED, true);
    }

    case Action::Shadow: {
        return std::make_unique<GroundDrive>(decision.target, 1500.f, false);
    }

    case Action::Rotate: {
        // Smart rotation: wave dash or speed flip if far from target
        float dist = car.position.dist(decision.target);
        if (config_.enable_speed_flips && dist > 3000.f && car.on_ground && car.boost < 20.f) {
            return std::make_unique<SpeedFlip>();
        }
        return std::make_unique<GroundDrive>(decision.target, rl::CAR_MAX_SPEED, true);
    }

    case Action::GetBoost: {
        return std::make_unique<DriveTo>(decision.target, true);
    }

    case Action::Challenge: {
        // Drive straight at ball with speed
        return std::make_unique<GroundDrive>(ball.position, rl::CAR_MAX_SPEED, true);
    }

    case Action::Recover: {
        return std::make_unique<Recovery>();
    }

    case Action::Wait:
    default:
        return nullptr;
    }
}

void Bot::log_decision(const Decision& decision) {
    static const char* action_names[] = {
        "Kickoff", "Attack", "AerialShot", "Dribble", "FlickShot",
        "CeilingShot", "DoubleTap", "FlipResetShot", "Defend",
        "AerialClear", "Rotate", "GetBoost", "Shadow", "Challenge",
        "Recover", "Wait"
    };
    int idx = static_cast<int>(decision.action);
    if (idx >= 0 && idx < 16) {
        printf("[kumori] %s (urgency=%.2f conf=%.2f)\n",
               action_names[idx], decision.urgency, decision.confidence);
    }
}

} // namespace kumori
