#include "warzone/reader.h"
#include "warzone/aim_assist.h"
#include "warzone/mouse.h"
#include <cstdio>
#include <csignal>
#include <thread>
#include <chrono>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

static bool g_running = true;

void signal_handler(int) {
    g_running = false;
}

void print_banner() {
    printf("\n");
    printf("  kumori-wz v1.0\n");
    printf("  Warzone AI Aim Assist\n");
    printf("  ===================================\n\n");
}

void print_config(const warzone::AimAssistConfig& cfg) {
    const char* priority_names[] = {"crosshair-nearest", "nearest", "threatened"};
    const char* bone_names[] = {"?", "?", "pelvis", "?", "upper-chest", "chest", "neck", "head"};

    printf("  Config:\n");
    printf("    FOV:           %.1f deg\n", cfg.fov);
    printf("    Strength:      %.0f%%\n", cfg.strength * 100.f);
    printf("    Smoothing:     %.1f\n", cfg.smoothing);
    printf("    Target bone:   %s (%u)\n",
           cfg.target_bone < 8 ? bone_names[cfg.target_bone] : "custom", cfg.target_bone);
    printf("    Activation:    %s%s\n",
           cfg.require_ads ? "ADS" : "always",
           cfg.require_firing ? " + firing" : "");
    printf("    Priority:      %s\n", priority_names[static_cast<int>(cfg.priority)]);
    printf("    Sticky aim:    %s (%.1f deg, %.0f%%)\n",
           cfg.sticky_aim ? "ON" : "OFF", cfg.sticky_radius, cfg.sticky_strength * 100.f);
    printf("    Lead targets:  %s\n", cfg.lead_targets ? "ON" : "OFF");
    printf("    Max distance:  %.0fm\n", cfg.max_distance);
    printf("    Reaction:      %.0fms\n", cfg.reaction_delay * 1000.f);
    printf("    Jitter:        %.2f deg\n", cfg.micro_jitter);
    printf("    Toggle key:    0x%02X\n", cfg.toggle_key);
    printf("\n");
}

int main(int argc, char* argv[]) {
    print_banner();

    warzone::AimAssistConfig config;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--fov" && i + 1 < argc)
            config.fov = std::stof(argv[++i]);
        else if (arg == "--strength" && i + 1 < argc)
            config.strength = std::stof(argv[++i]) / 100.f;
        else if (arg == "--smooth" && i + 1 < argc)
            config.smoothing = std::stof(argv[++i]);
        else if (arg == "--head")
            config.target_bone = warzone::offsets::BONE_HEAD;
        else if (arg == "--neck")
            config.target_bone = warzone::offsets::BONE_NECK;
        else if (arg == "--chest")
            config.target_bone = warzone::offsets::BONE_CHEST;
        else if (arg == "--bone" && i + 1 < argc)
            config.target_bone = std::stoul(argv[++i]);
        else if (arg == "--always-on") {
            config.require_ads = false;
            config.require_firing = false;
        }
        else if (arg == "--ads-only") {
            config.require_ads = true;
            config.require_firing = false;
        }
        else if (arg == "--fire-only") {
            config.require_ads = false;
            config.require_firing = true;
        }
        else if (arg == "--ads-fire") {
            config.require_ads = true;
            config.require_firing = true;
        }
        else if (arg == "--no-sticky")
            config.sticky_aim = false;
        else if (arg == "--no-lead")
            config.lead_targets = false;
        else if (arg == "--no-jitter")
            config.micro_jitter = 0.f;
        else if (arg == "--max-dist" && i + 1 < argc)
            config.max_distance = std::stof(argv[++i]);
        else if (arg == "--reaction" && i + 1 < argc)
            config.reaction_delay = std::stof(argv[++i]) / 1000.f;
        else if (arg == "--nearest")
            config.priority = warzone::AimAssistConfig::Priority::Nearest;
        else if (arg == "--crosshair")
            config.priority = warzone::AimAssistConfig::Priority::CrosshairNearest;
        else if (arg == "--aggressive") {
            config.strength = 0.7f;
            config.smoothing = 4.f;
            config.reaction_delay = 0.04f;
            config.micro_jitter = 0.05f;
        }
        else if (arg == "--legit") {
            config.strength = 0.25f;
            config.smoothing = 14.f;
            config.reaction_delay = 0.12f;
            config.micro_jitter = 0.25f;
            config.overshoot_chance = 0.12f;
        }
        else if (arg == "--help") {
            printf("  Usage: kumori-wz [options]\n\n");
            printf("  Strength / Feel:\n");
            printf("    --fov <deg>        FOV radius (default: 20)\n");
            printf("    --strength <%%>     Correction strength 0-100 (default: 45)\n");
            printf("    --smooth <val>     Smoothing factor (default: 8, lower=snappier)\n");
            printf("    --reaction <ms>    Reaction delay in ms (default: 80)\n");
            printf("    --no-jitter        Disable micro-jitter humanization\n");
            printf("    --no-sticky        Disable sticky aim slowdown\n");
            printf("    --no-lead          Disable target leading\n");
            printf("\n");
            printf("  Presets:\n");
            printf("    --legit            Low strength, high smoothing, more human\n");
            printf("    --aggressive       High strength, low smoothing, fast\n");
            printf("\n");
            printf("  Targeting:\n");
            printf("    --head             Target head (default)\n");
            printf("    --neck             Target neck\n");
            printf("    --chest            Target chest\n");
            printf("    --bone <id>        Target specific bone\n");
            printf("    --nearest          Priority: closest enemy\n");
            printf("    --crosshair        Priority: nearest to crosshair (default)\n");
            printf("    --max-dist <m>     Max distance in meters (default: 500)\n");
            printf("\n");
            printf("  Activation:\n");
            printf("    --ads-only         Active while ADS (default)\n");
            printf("    --fire-only        Active while firing\n");
            printf("    --ads-fire         Active while ADS + firing\n");
            printf("    --always-on        Always active (not recommended)\n");
            printf("\n");
            return 0;
        }
    }

    print_config(config);

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    warzone::GameReader reader;
    warzone::AimAssist aim;
    aim.set_config(config);

    printf("[wz] waiting for Warzone (%s)...\n", warzone::offsets::GAME_EXE);

    while (g_running && !reader.attach()) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    if (!g_running) return 0;

    printf("[wz] attached to Warzone\n");
    printf("[wz] aim assist active — mouse5 to toggle, Ctrl+C to exit\n\n");

    auto last_tick = std::chrono::high_resolution_clock::now();
    auto last_status = std::chrono::steady_clock::now();

    while (g_running) {
        if (!reader.is_attached()) {
            printf("[wz] lost game, reconnecting...\n");
            reader.detach();
            while (g_running && !reader.attach()) {
                std::this_thread::sleep_for(std::chrono::seconds(2));
            }
            if (!g_running) break;
            printf("[wz] re-attached\n");
        }

        // Delta time
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - last_tick).count();
        last_tick = now;

        // Clamp dt to prevent huge corrections after lag spikes
        dt = std::min(dt, 0.05f);

        // Run aim assist
        int dx = 0, dy = 0;
        bool corrected = aim.tick(reader, dt, dx, dy);

        // Send mouse movement
        if (corrected) {
            warzone::send_mouse_delta(dx, dy);
        }

        // Status print every 3 seconds
        auto status_now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(status_now - last_status).count() >= 3) {
            last_status = status_now;
            if (aim.has_target()) {
                const auto& t = aim.current_target();
                printf("[wz] target: idx=%d fov=%.1f dist=%.0fm sticky=%.0f%% %s\n",
                       t.index, t.fov_dist, t.distance,
                       (1.f - aim.sticky_multiplier()) * 100.f,
                       corrected ? "CORRECTING" : "tracking");
            } else {
                printf("[wz] no target | %s\n",
                       aim.is_enabled() ? "ACTIVE" : "DISABLED");
            }
        }

        // Target ~1000hz for smooth mouse output
        std::this_thread::sleep_for(std::chrono::microseconds(1000));
    }

    reader.detach();
    printf("\n[wz] shut down\n");
    return 0;
}
