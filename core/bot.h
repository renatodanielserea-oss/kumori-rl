#pragma once
#include "core/game_state.h"
#include "core/input_state.h"
#include "core/physics.h"
#include "strategy/strategy.h"
#include "humanization/humanizer.h"
#include "mechanics/mechanic.h"
#include "memory/reader.h"
#include "input/controller.h"
#include "overlay/overlay.h"
#include <memory>
#include <chrono>

namespace kumori {

struct BotConfig {
    HumanizationConfig humanization;
    bool enable_aerials      = true;
    bool enable_flip_resets  = true;
    bool enable_ceiling_shots = true;
    bool enable_double_taps  = true;
    bool enable_dribble      = true;
    bool enable_flicks       = true;
    bool enable_speed_flips  = true;
    bool enable_wave_dashes  = true;
    bool enable_half_flips   = true;
    float aggression         = 0.7f;  // 0=passive, 1=full send
};

class Bot {
public:
    Bot();
    ~Bot();

    bool start();
    void stop();
    bool is_running() const { return running_; }

    // Main loop — call this or let run() handle it
    void tick();

    // Blocking run loop
    void run();

    void set_config(const BotConfig& config) { config_ = config; }

private:
    BotConfig config_;
    MemoryReader reader_;
    VirtualController controller_;
    Strategy strategy_;
    Humanizer humanizer_;
    GameState state_;
    BallPrediction prediction_;

    Overlay overlay_;
    std::unique_ptr<Mechanic> active_mechanic_;
    Action current_action_ = Action::Wait;
    Decision last_decision_;

    bool running_ = false;
    std::chrono::high_resolution_clock::time_point last_tick_;

    // Execute a decision by selecting and running the right mechanic
    ControllerInput execute(const Decision& decision);

    // Mechanic factories
    std::unique_ptr<Mechanic> create_mechanic(const Decision& decision);

    // Utility
    void log_decision(const Decision& decision);
};

} // namespace kumori
