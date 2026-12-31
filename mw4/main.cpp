#include "mw4/reader.h"
#include "mw4/silent_aim.h"
#include <cstdio>
#include <csignal>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#endif

static bool g_running = true;

void signal_handler(int) {
    g_running = false;
}

void print_banner() {
    printf("\n");
    printf("  kumori-mw4 v1.0\n");
    printf("  External Silent Aim\n");
    printf("  ===================================\n\n");
}

void print_config(const mw4::SilentAimConfig& cfg) {
    printf("  Config:\n");
    printf("    FOV:           %.1f deg\n", cfg.fov);
    printf("    Target bone:   %u\n", cfg.target_bone);
    printf("    Fire-lock:     %s\n", cfg.fire_lock_only ? "ON" : "OFF");
    printf("    Max distance:  %.0f\n", cfg.max_distance);
    printf("    Toggle key:    0x%02X\n", cfg.toggle_key);
    printf("    Vis check:     %s\n", cfg.require_visible ? "ON" : "OFF");
    printf("\n");
}

int main(int argc, char* argv[]) {
    print_banner();

    mw4::SilentAimConfig config;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--fov" && i + 1 < argc)
            config.fov = std::stof(argv[++i]);
        else if (arg == "--bone" && i + 1 < argc)
            config.target_bone = std::stoul(argv[++i]);
        else if (arg == "--head")
            config.target_bone = mw4::offsets::BONE_HEAD;
        else if (arg == "--neck")
            config.target_bone = mw4::offsets::BONE_NECK;
        else if (arg == "--chest")
            config.target_bone = mw4::offsets::BONE_CHEST;
        else if (arg == "--continuous")
            config.fire_lock_only = false;
        else if (arg == "--max-dist" && i + 1 < argc)
            config.max_distance = std::stof(argv[++i]);
        else if (arg == "--nearest")
            config.priority = mw4::SilentAimConfig::Priority::Nearest;
        else if (arg == "--crosshair")
            config.priority = mw4::SilentAimConfig::Priority::CrosshairNearest;
        else if (arg == "--help") {
            printf("  Usage: kumori-mw4 [options]\n\n");
            printf("  --fov <deg>      FOV radius in degrees (default: 15)\n");
            printf("  --head           Target head bone (default)\n");
            printf("  --neck           Target neck bone\n");
            printf("  --chest          Target chest bone\n");
            printf("  --bone <id>      Target specific bone ID\n");
            printf("  --continuous     Continuous aim correction (not silent)\n");
            printf("  --max-dist <f>   Max targeting distance (default: 10000)\n");
            printf("  --nearest        Prioritize nearest enemy\n");
            printf("  --crosshair      Prioritize closest to crosshair (default)\n");
            printf("\n");
            return 0;
        }
    }

    print_config(config);

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    mw4::GameReader reader;
    mw4::SilentAim aim;
    aim.set_config(config);

    printf("[mw4] waiting for game process (%s)...\n", mw4::offsets::GAME_EXE);

    // Wait for game to start
    while (g_running && !reader.attach()) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    if (!g_running) return 0;

    printf("[mw4] attached to game (PID found, base resolved)\n");
    printf("[mw4] silent aim active — press mouse5 to toggle, Ctrl+C to exit\n\n");

    // Main loop — run at ~500hz for responsive aim correction
    auto last_status = std::chrono::steady_clock::now();

    while (g_running) {
        if (!reader.is_attached()) {
            printf("[mw4] lost connection to game, re-attaching...\n");
            reader.detach();
            while (g_running && !reader.attach()) {
                std::this_thread::sleep_for(std::chrono::seconds(2));
            }
            if (!g_running) break;
            printf("[mw4] re-attached\n");
        }

        bool adjusted = aim.tick(reader);

        // Status print every 5 seconds
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - last_status).count() >= 5) {
            last_status = now;
            if (aim.has_target()) {
                const auto& t = aim.last_target();
                printf("[mw4] target: idx=%d fov=%.1f dist=%.0f %s\n",
                       t.index, t.fov, t.distance,
                       adjusted ? "(LOCKED)" : "");
            } else {
                printf("[mw4] no target in FOV (%.1f deg) | %s\n",
                       aim.config().fov,
                       aim.is_enabled() ? "ACTIVE" : "DISABLED");
            }
        }

        // Sleep to target ~500hz
        std::this_thread::sleep_for(std::chrono::microseconds(2000));
    }

    reader.detach();
    printf("\n[mw4] shut down\n");
    return 0;
}
