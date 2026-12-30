#pragma once
#include "math/vec.h"

namespace kumori::wz {

struct Color {
    float r, g, b, a;
    static Color red()    { return {1.f, 0.f, 0.f, 1.f}; }
    static Color green()  { return {0.f, 1.f, 0.f, 1.f}; }
    static Color blue()   { return {0.f, 0.4f, 1.f, 1.f}; }
    static Color yellow() { return {1.f, 1.f, 0.f, 1.f}; }
    static Color white()  { return {1.f, 1.f, 1.f, 1.f}; }
    static Color cyan()   { return {0.f, 1.f, 1.f, 1.f}; }
    static Color orange() { return {1.f, 0.5f, 0.f, 1.f}; }
    static Color purple() { return {0.7f, 0.f, 1.f, 1.f}; }
};

struct AimbotSettings {
    bool enabled = true;
    float fov = 15.f;                  // Screen-space FOV circle radius in pixels
    float smooth = 5.f;               // Higher = slower aim movement
    float smooth_min = 2.f;           // Min smoothing (close range)
    float smooth_max = 8.f;           // Max smoothing (long range)
    bool dynamic_smooth = true;       // Scale smoothing with distance
    int bone_target = 7;              // Default: head (see offsets.h bone namespace)
    int bone_fallback = 5;            // Fallback: chest
    bool bone_scan = false;           // Scan through bones for visible one
    float max_distance = 500.f;       // Max target distance in meters
    bool visibility_check = true;     // Only aim at visible targets
    float target_switch_delay = 0.2f; // Seconds before switching targets
    bool sticky_target = true;        // Keep current target while in FOV
    int activation_key = VK_RBUTTON;  // ADS = aimbot active
};

struct ESPSettings {
    bool enabled = true;
    bool box = true;
    bool skeleton = true;
    bool snapline = false;
    bool name = true;
    bool distance = true;
    bool health_bar = false;          // Requires health offset (not always available)
    bool weapon = false;              // Requires weapon name resolution
    bool head_dot = true;
    float max_distance = 400.f;
    Color enemy_color = Color::red();
    Color enemy_visible_color = Color::green();
    Color team_color = Color::blue();
    bool team_esp = false;
    float box_thickness = 1.5f;
    float skeleton_thickness = 1.f;
};

struct RadarSettings {
    bool enabled = true;
    float x = 50.f;                   // Radar position on screen
    float y = 50.f;
    float size = 200.f;               // Radar size in pixels
    float range = 150.f;              // Radar range in meters
    Color background = {0.f, 0.f, 0.f, 0.5f};
    Color enemy_dot = Color::red();
    Color team_dot = Color::blue();
    float dot_size = 3.f;
};

struct NoRecoilSettings {
    bool enabled = true;
    float strength = 0.7f;            // 0-1, how much recoil to cancel
};

struct HumanizationSettings {
    float aim_noise = 0.3f;           // Random aim jitter in pixels
    float reaction_time = 0.15f;      // Seconds before aimbot reacts to new target
    float reaction_variance = 0.05f;  // Random variance on reaction time
    float smooth_curve = 2.f;         // Bezier curve power for aim path
    float overshoot_chance = 0.1f;    // Chance to slightly overshoot target
    float overshoot_amount = 2.f;     // Pixels of overshoot
    bool micro_adjustments = true;    // Small corrections near target
    float micro_adjust_range = 5.f;   // Pixels range for micro corrections
};

struct Settings {
    AimbotSettings aimbot;
    ESPSettings esp;
    RadarSettings radar;
    NoRecoilSettings no_recoil;
    HumanizationSettings humanization;

    // Global
    bool overlay_visible = true;
    int menu_key = VK_INSERT;         // Toggle menu
    int panic_key = VK_END;           // Kill switch — disable everything
};

} // namespace kumori::wz
