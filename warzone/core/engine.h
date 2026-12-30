#pragma once
#include "core/game_state.h"
#include "core/game_reader.h"
#include "features/aimbot.h"
#include "features/esp.h"
#include "features/radar.h"
#include "features/no_recoil.h"
#include "humanization/humanizer.h"
#include "input/mouse.h"
#include "overlay/overlay.h"
#include "config/settings.h"
#include <memory>
#include <atomic>

namespace kumori::wz {

class Engine {
public:
    Engine();

    bool start();
    void run();
    void stop();

    Settings& settings() { return settings_; }

private:
    std::shared_ptr<MemoryReader> mem_;
    std::unique_ptr<GameReader> reader_;
    Overlay overlay_;
    GameState state_;
    Settings settings_;

    // Features
    Aimbot aimbot_;
    ESP esp_;
    Radar radar_;
    NoRecoil no_recoil_;
    Humanizer humanizer_;
    MouseInput mouse_;

    std::atomic<bool> running_{false};

    void tick();
    void process_input();
    void handle_hotkeys();
    void draw_fov_circle();
    void draw_watermark();
};

} // namespace kumori::wz
