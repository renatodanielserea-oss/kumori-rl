#pragma once
#include "core/game_state.h"
#include "core/input_state.h"
#include "strategy/strategy.h"
#include <string>
#include <functional>

#ifdef _WIN32
#include <windows.h>
#include <d2d1.h>
#include <d2d1_1.h>
#include <dwrite.h>
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#endif

namespace kumori {

struct OverlayState {
    Action current_action = Action::Wait;
    float urgency         = 0.f;
    float confidence      = 0.f;
    float boost           = 0.f;
    float speed           = 0.f;
    float ball_dist       = 0.f;
    bool on_ground        = true;
    bool has_flip         = false;
    bool supersonic       = false;
    const char* mechanic_name = "None";
    float reaction_ms     = 180.f;
    int our_score         = 0;
    int their_score       = 0;
    float game_time       = 300.f;
    bool is_kickoff       = false;
    ControllerInput input;
};

enum class OverlayTab {
    Status = 0,
    Mechanics,
    Humanize,
    Settings,
    COUNT
};

struct OverlaySettings {
    // Mechanic toggles (synced back to BotConfig)
    bool enable_aerials      = true;
    bool enable_flip_resets  = true;
    bool enable_ceiling_shots = true;
    bool enable_double_taps  = true;
    bool enable_dribble      = true;
    bool enable_flicks       = true;
    bool enable_speed_flips  = true;
    bool enable_wave_dashes  = true;
    bool enable_half_flips   = true;

    // Humanization
    float reaction_time_base = 0.18f;
    float reaction_time_var  = 0.06f;
    float input_noise        = 0.03f;
    float steer_smoothing    = 0.15f;
    float mistake_chance     = 0.005f;
    float whiff_chance       = 0.008f;
    float boost_waste_chance = 0.03f;
    bool enable_whiffs       = true;

    // Play style
    float aggression         = 0.7f;

    // Overlay
    float opacity            = 0.92f;
    bool show_input_display  = true;
    bool show_boost_ring     = true;
    bool stream_proof        = true;
};

using SettingsCallback = std::function<void(const OverlaySettings&)>;

class Overlay {
public:
    Overlay();
    ~Overlay();

    bool initialize(int screen_w = 0, int screen_h = 0);
    void shutdown();
    void render(const OverlayState& state);
    void toggle_visibility();
    void toggle_interactable();
    bool is_visible() const { return visible_; }
    void process_messages();
    void set_settings_callback(SettingsCallback cb) { on_settings_changed_ = cb; }

    OverlaySettings& settings() { return settings_; }

private:
#ifdef _WIN32
    HWND hwnd_ = nullptr;
    ID2D1Factory* d2d_factory_ = nullptr;
    ID2D1HwndRenderTarget* render_target_ = nullptr;
    IDWriteFactory* dwrite_factory_ = nullptr;

    // Brushes
    ID2D1SolidColorBrush* brush_bg_ = nullptr;
    ID2D1SolidColorBrush* brush_accent_ = nullptr;
    ID2D1SolidColorBrush* brush_text_ = nullptr;
    ID2D1SolidColorBrush* brush_dim_ = nullptr;
    ID2D1SolidColorBrush* brush_green_ = nullptr;
    ID2D1SolidColorBrush* brush_yellow_ = nullptr;
    ID2D1SolidColorBrush* brush_red_ = nullptr;
    ID2D1SolidColorBrush* brush_cyan_ = nullptr;
    ID2D1SolidColorBrush* brush_panel_ = nullptr;
    ID2D1SolidColorBrush* brush_border_ = nullptr;
    ID2D1SolidColorBrush* brush_tab_active_ = nullptr;
    ID2D1SolidColorBrush* brush_tab_hover_ = nullptr;
    ID2D1SolidColorBrush* brush_toggle_on_ = nullptr;
    ID2D1SolidColorBrush* brush_toggle_off_ = nullptr;
    ID2D1SolidColorBrush* brush_slider_bg_ = nullptr;
    ID2D1SolidColorBrush* brush_slider_fill_ = nullptr;

    // Text formats
    IDWriteTextFormat* fmt_title_ = nullptr;
    IDWriteTextFormat* fmt_large_ = nullptr;
    IDWriteTextFormat* fmt_body_ = nullptr;
    IDWriteTextFormat* fmt_small_ = nullptr;
    IDWriteTextFormat* fmt_mono_ = nullptr;
    IDWriteTextFormat* fmt_mono_large_ = nullptr;
    IDWriteTextFormat* fmt_tab_ = nullptr;

    bool create_window(int screen_w, int screen_h);
    bool create_resources();
    void discard_resources();
    void apply_anti_detection();
    void randomize_window_class(wchar_t* buf, int len);

    // Tab renderers
    float draw_header(float x, float y, float w);
    float draw_tab_bar(float x, float y, float w);
    float draw_status_tab(const OverlayState& state, float x, float y, float w);
    float draw_mechanics_tab(float x, float y, float w);
    float draw_humanize_tab(float x, float y, float w);
    float draw_settings_tab(float x, float y, float w);

    // Widget primitives
    void draw_bar(float x, float y, float w, float h, float fill, ID2D1SolidColorBrush* color);
    void draw_toggle(const wchar_t* label, bool* value, float x, float y, float w);
    void draw_slider(const wchar_t* label, float* value, float min_val, float max_val, float x, float y, float w);
    void draw_boost_ring(float cx, float cy, float radius, float value);
    void draw_text(const wchar_t* text, IDWriteTextFormat* fmt, float x, float y, float w, float h, ID2D1SolidColorBrush* brush);
    void draw_section_header(const wchar_t* text, float x, float y, float w);

    // Input handling for interactive mode
    bool hit_test(float x, float y, float w, float h);
    void handle_click(int mx, int my);

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    wchar_t wnd_class_name_[32] = {};
#endif

    bool visible_ = true;
    bool interactable_ = false;
    int width_ = 320;
    int height_ = 580;
    OverlayTab active_tab_ = OverlayTab::Status;
    OverlaySettings settings_;
    SettingsCallback on_settings_changed_;

    // Mouse state for interactive widgets
    int mouse_x_ = 0;
    int mouse_y_ = 0;
    bool mouse_down_ = false;
    bool mouse_clicked_ = false;
    int drag_slider_id_ = -1;
};

} // namespace kumori
