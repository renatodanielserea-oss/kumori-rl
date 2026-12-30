#include "core/bot.h"
#include <cstdio>
#include <csignal>

static kumori::Bot* g_bot = nullptr;

void signal_handler(int) {
    if (g_bot) g_bot->stop();
}

void print_banner() {
    printf("\n");
    printf("  kumori-rl v1.0\n");
    printf("  Rocket League Bot — SSL rank play\n");
    printf("  ===================================\n\n");
}

void print_config(const kumori::BotConfig& cfg) {
    printf("  Config:\n");
    printf("    Aerials:       %s\n", cfg.enable_aerials ? "ON" : "OFF");
    printf("    Flip resets:   %s\n", cfg.enable_flip_resets ? "ON" : "OFF");
    printf("    Ceiling shots: %s\n", cfg.enable_ceiling_shots ? "ON" : "OFF");
    printf("    Double taps:   %s\n", cfg.enable_double_taps ? "ON" : "OFF");
    printf("    Dribble:       %s\n", cfg.enable_dribble ? "ON" : "OFF");
    printf("    Flicks:        %s\n", cfg.enable_flicks ? "ON" : "OFF");
    printf("    Speed flips:   %s\n", cfg.enable_speed_flips ? "ON" : "OFF");
    printf("    Wave dashes:   %s\n", cfg.enable_wave_dashes ? "ON" : "OFF");
    printf("    Half flips:    %s\n", cfg.enable_half_flips ? "ON" : "OFF");
    printf("    Aggression:    %.0f%%\n", cfg.aggression * 100.f);
    printf("    Reaction time: %.0fms +/- %.0fms\n",
           cfg.humanization.reaction_time_base * 1000.f,
           cfg.humanization.reaction_time_var * 1000.f);
    printf("\n");
}

int main(int argc, char* argv[]) {
    print_banner();

    kumori::BotConfig config;

    // Parse command line args
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--no-aerials")        config.enable_aerials = false;
        else if (arg == "--no-resets")    config.enable_flip_resets = false;
        else if (arg == "--no-ceiling")   config.enable_ceiling_shots = false;
        else if (arg == "--no-double")    config.enable_double_taps = false;
        else if (arg == "--no-dribble")   config.enable_dribble = false;
        else if (arg == "--no-flicks")    config.enable_flicks = false;
        else if (arg == "--no-speedflip") config.enable_speed_flips = false;
        else if (arg == "--no-wavedash") config.enable_wave_dashes = false;
        else if (arg == "--no-halfflip") config.enable_half_flips = false;
        else if (arg == "--passive")      config.aggression = 0.3f;
        else if (arg == "--aggressive")   config.aggression = 0.9f;
        else if (arg == "--inhuman") {
            // Disable humanization for testing
            config.humanization.reaction_time_base = 0.02f;
            config.humanization.reaction_time_var = 0.01f;
            config.humanization.input_noise = 0.f;
            config.humanization.mistake_chance = 0.f;
            config.humanization.whiff_chance = 0.f;
        }
        else if (arg == "--help") {
            printf("  Usage: kumori [options]\n\n");
            printf("  --no-aerials     Disable aerial mechanics\n");
            printf("  --no-resets      Disable flip resets\n");
            printf("  --no-ceiling     Disable ceiling shots\n");
            printf("  --no-double      Disable double taps\n");
            printf("  --no-dribble     Disable dribbling\n");
            printf("  --no-flicks      Disable flick mechanics\n");
            printf("  --no-speedflip   Disable speed flips\n");
            printf("  --no-wavedash    Disable wave dashes\n");
            printf("  --no-halfflip    Disable half flips\n");
            printf("  --passive        Lower aggression (30%%)\n");
            printf("  --aggressive     Higher aggression (90%%)\n");
            printf("  --inhuman        Disable humanization (for testing)\n");
            printf("\n");
            return 0;
        }
    }

    print_config(config);

    // Set up signal handler for clean shutdown
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    kumori::Bot bot;
    g_bot = &bot;
    bot.set_config(config);

    if (!bot.start()) {
        printf("[kumori] failed to start. make sure:\n");
        printf("  1. Rocket League is running\n");
        printf("  2. ViGEmBus driver is installed\n");
        printf("  3. Running as administrator\n");
        return 1;
    }

    // Run the bot loop
    bot.run();

    g_bot = nullptr;
    return 0;
}
