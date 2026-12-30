#pragma once
#include "mw4/structs.h"
#include "mw4/reader.h"
#include <vector>
#include <chrono>

namespace mw4 {

class SilentAim {
public:
    SilentAim();
    ~SilentAim() = default;

    void set_config(const SilentAimConfig& cfg) { config_ = cfg; }
    const SilentAimConfig& config() const { return config_; }

    // Main tick — call this every frame
    // Returns true if aim was adjusted this frame
    bool tick(GameReader& reader);

    // Toggle on/off
    void toggle() { config_.enabled = !config_.enabled; }
    bool is_enabled() const { return config_.enabled; }

    // Last target info (for overlay/debug)
    const AimTarget& last_target() const { return last_target_; }
    bool has_target() const { return last_target_.index >= 0; }

private:
    SilentAimConfig config_;
    AimTarget last_target_;

    // State tracking
    bool was_firing_       = false;
    bool aim_locked_       = false;
    Vec2 original_angles_  = {};
    Vec2 corrected_angles_ = {};

    // Select the best target from the player list
    AimTarget select_target(const Vec3& view_origin, const Vec2& view_angles,
                            const std::vector<Player>& players, int local_team,
                            GameReader& reader);

    // Clamp angles to valid range
    static Vec2 clamp_angles(Vec2 angles);
};

} // namespace mw4
