#include "core/engine.h"
#include <cstdio>
#include <chrono>
#include <thread>

namespace kumori::wz {

Engine::Engine() {
    mem_ = std::make_shared<RPMReader>();
    reader_ = std::make_unique<GameReader>(mem_);
}

bool Engine::start() {
    printf("[kumori-wz] attaching to game...\n");

    if (!reader_->connect()) {
        printf("[kumori-wz] failed to attach. is the game running?\n");
        return false;
    }
    printf("[kumori-wz] attached to process.\n");

    printf("[kumori-wz] creating overlay...\n");
    if (!overlay_.create("Call of Duty")) {
        printf("[kumori-wz] overlay failed. is the game window visible?\n");
        reader_->disconnect();
        return false;
    }
    printf("[kumori-wz] overlay active.\n");

    running_ = true;
    return true;
}

void Engine::run() {
    using Clock = std::chrono::high_resolution_clock;
    constexpr auto target_frametime = std::chrono::microseconds(6944); // ~144fps

    while (running_) {
        auto frame_start = Clock::now();

        tick();

        auto elapsed = Clock::now() - frame_start;
        if (elapsed < target_frametime) {
            std::this_thread::sleep_for(target_frametime - elapsed);
        }
    }

    overlay_.destroy();
    reader_->disconnect();
}

void Engine::stop() {
    running_ = false;
}

void Engine::tick() {
    handle_hotkeys();

    // Read game state
    if (!reader_->update(state_)) {
        // Lost connection — try to reattach
        reader_->disconnect();
        std::this_thread::sleep_for(std::chrono::seconds(2));
        if (!reader_->connect()) return;
    }

    if (!state_.in_game) {
        // Just draw watermark when not in match
        if (overlay_.begin_frame()) {
            draw_watermark();
            overlay_.end_frame();
        }
        return;
    }

    // Update features
    if (settings_.aimbot.enabled) {
        aimbot_.update(state_, settings_.aimbot, humanizer_);
    }

    if (settings_.no_recoil.enabled) {
        no_recoil_.update(state_, settings_.no_recoil);
    }

    // Apply aim + recoil compensation via mouse
    process_input();

    // Render overlay
    if (settings_.overlay_visible && overlay_.begin_frame()) {
        if (settings_.esp.enabled) {
            esp_.render(state_, settings_.esp, overlay_, aimbot_.target_index());
        }
        if (settings_.radar.enabled) {
            radar_.render(state_, settings_.radar, overlay_);
        }
        if (settings_.aimbot.enabled) {
            draw_fov_circle();
        }
        draw_watermark();
        overlay_.end_frame();
    }
}

void Engine::process_input() {
    float aim_dx = 0.f, aim_dy = 0.f;
    float recoil_dx = 0.f, recoil_dy = 0.f;

    aimbot_.get_aim_delta(aim_dx, aim_dy);
    no_recoil_.get_compensation(recoil_dx, recoil_dy);

    float total_dx = aim_dx + recoil_dx;
    float total_dy = aim_dy + recoil_dy;

    if (total_dx != 0.f || total_dy != 0.f) {
        mouse_.move(total_dx, total_dy);
    }
}

void Engine::handle_hotkeys() {
    // Menu toggle
    if (GetAsyncKeyState(settings_.menu_key) & 1) {
        settings_.overlay_visible = !settings_.overlay_visible;
    }

    // Panic key — disable everything
    if (GetAsyncKeyState(settings_.panic_key) & 1) {
        settings_.aimbot.enabled = false;
        settings_.esp.enabled = false;
        settings_.radar.enabled = false;
        settings_.no_recoil.enabled = false;
        settings_.overlay_visible = false;
        printf("[kumori-wz] PANIC — all features disabled\n");
    }

    // Quick toggles
    if (GetAsyncKeyState(VK_F1) & 1) {
        settings_.aimbot.enabled = !settings_.aimbot.enabled;
        printf("[kumori-wz] aimbot: %s\n",
               settings_.aimbot.enabled ? "ON" : "OFF");
    }
    if (GetAsyncKeyState(VK_F2) & 1) {
        settings_.esp.enabled = !settings_.esp.enabled;
        printf("[kumori-wz] ESP: %s\n",
               settings_.esp.enabled ? "ON" : "OFF");
    }
    if (GetAsyncKeyState(VK_F3) & 1) {
        settings_.radar.enabled = !settings_.radar.enabled;
        printf("[kumori-wz] radar: %s\n",
               settings_.radar.enabled ? "ON" : "OFF");
    }
    if (GetAsyncKeyState(VK_F4) & 1) {
        settings_.no_recoil.enabled = !settings_.no_recoil.enabled;
        printf("[kumori-wz] no recoil: %s\n",
               settings_.no_recoil.enabled ? "ON" : "OFF");
    }
}

void Engine::draw_fov_circle() {
    if (!settings_.aimbot.enabled) return;

    float cx = static_cast<float>(overlay_.width()) / 2.f;
    float cy = static_cast<float>(overlay_.height()) / 2.f;

    overlay_.draw_circle(cx, cy, settings_.aimbot.fov,
                        {1.f, 1.f, 1.f, 0.15f}, 1.f);
}

void Engine::draw_watermark() {
    overlay_.draw_text(10.f, 10.f, "kumori-wz",
                      {0.6f, 0.4f, 1.f, 0.5f}, 14.f);
}

} // namespace kumori::wz
