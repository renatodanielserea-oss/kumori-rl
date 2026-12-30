#include "core/engine.h"
#include <cstdio>
#include <csignal>
#include <string>

static kumori::wz::Engine* g_engine = nullptr;

void signal_handler(int) {
    if (g_engine) g_engine->stop();
}

void print_banner() {
    printf("\n");
    printf("  kumori-wz v1.0\n");
    printf("  External — MW4 / Warzone\n");
    printf("  ========================\n\n");
}

void print_help() {
    printf("  Hotkeys:\n");
    printf("    INSERT     Toggle overlay\n");
    printf("    END        Panic — disable all\n");
    printf("    F1         Toggle aimbot\n");
    printf("    F2         Toggle ESP\n");
    printf("    F3         Toggle radar\n");
    printf("    F4         Toggle no recoil\n");
    printf("    RMB (ADS)  Activate aimbot\n");
    printf("    Ctrl+C     Exit\n\n");
}

int main(int argc, char* argv[]) {
    print_banner();

    kumori::wz::Engine engine;
    auto& cfg = engine.settings();

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--no-aimbot")       cfg.aimbot.enabled = false;
        else if (arg == "--no-esp")     cfg.esp.enabled = false;
        else if (arg == "--no-radar")   cfg.radar.enabled = false;
        else if (arg == "--no-recoil")  cfg.no_recoil.enabled = false;
        else if (arg == "--esp-only") {
            cfg.aimbot.enabled = false;
            cfg.no_recoil.enabled = false;
        }
        else if (arg == "--legit") {
            cfg.aimbot.fov = 6.f;
            cfg.aimbot.smooth = 8.f;
            cfg.aimbot.bone_target = 5; // Chest
            cfg.humanization.aim_noise = 0.5f;
            cfg.humanization.reaction_time = 0.2f;
            cfg.humanization.overshoot_chance = 0.15f;
            cfg.no_recoil.strength = 0.5f;
            printf("  [legit mode] conservative settings\n");
        }
        else if (arg == "--rage") {
            cfg.aimbot.fov = 180.f;
            cfg.aimbot.smooth = 1.f;
            cfg.aimbot.bone_target = 7; // Head
            cfg.aimbot.visibility_check = false;
            cfg.humanization.aim_noise = 0.f;
            cfg.humanization.reaction_time = 0.f;
            cfg.humanization.overshoot_chance = 0.f;
            cfg.no_recoil.strength = 1.f;
            printf("  [rage mode] max settings — not recommended\n");
        }
        else if (arg == "--smooth" && i + 1 < argc) {
            cfg.aimbot.smooth = std::stof(argv[++i]);
        }
        else if (arg == "--fov" && i + 1 < argc) {
            cfg.aimbot.fov = std::stof(argv[++i]);
        }
        else if (arg == "--bone" && i + 1 < argc) {
            cfg.aimbot.bone_target = std::stoi(argv[++i]);
        }
        else if (arg == "--help") {
            printf("  Usage: kumori-wz [options]\n\n");
            printf("  --no-aimbot       Disable aimbot\n");
            printf("  --no-esp          Disable ESP\n");
            printf("  --no-radar        Disable radar\n");
            printf("  --no-recoil       Disable recoil compensation\n");
            printf("  --esp-only        Only ESP, no aim assist\n");
            printf("  --legit           Conservative settings\n");
            printf("  --rage            Maximum settings (will get you banned)\n");
            printf("  --smooth <val>    Aim smoothing (1-20)\n");
            printf("  --fov <val>       Aimbot FOV in pixels\n");
            printf("  --bone <id>       Target bone (7=head, 5=chest)\n\n");
            print_help();
            return 0;
        }
    }

    printf("  Config:\n");
    printf("    Aimbot:     %s (fov=%.0f, smooth=%.1f, bone=%d)\n",
           cfg.aimbot.enabled ? "ON" : "OFF",
           cfg.aimbot.fov, cfg.aimbot.smooth, cfg.aimbot.bone_target);
    printf("    ESP:        %s (box=%s, skel=%s)\n",
           cfg.esp.enabled ? "ON" : "OFF",
           cfg.esp.box ? "yes" : "no",
           cfg.esp.skeleton ? "yes" : "no");
    printf("    Radar:      %s\n", cfg.radar.enabled ? "ON" : "OFF");
    printf("    No Recoil:  %s (%.0f%%)\n",
           cfg.no_recoil.enabled ? "ON" : "OFF",
           cfg.no_recoil.strength * 100.f);
    printf("    Humanize:   noise=%.1f, react=%.0fms\n\n",
           cfg.humanization.aim_noise,
           cfg.humanization.reaction_time * 1000.f);

    print_help();

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    g_engine = &engine;

    if (!engine.start()) {
        printf("[kumori-wz] start failed. make sure:\n");
        printf("  1. Game is running (cod.exe)\n");
        printf("  2. Running as administrator\n");
        return 1;
    }

    printf("[kumori-wz] running. Ctrl+C to stop.\n\n");
    engine.run();

    g_engine = nullptr;
    printf("[kumori-wz] stopped.\n");
    return 0;
}
