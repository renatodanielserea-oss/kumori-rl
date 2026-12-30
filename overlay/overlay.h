#pragma once
#include "core/game_state.h"
#include "core/input_state.h"
#include "strategy/strategy.h"
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <d2d1.h>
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
    bool visible          = true;
    ControllerInput input;
};

class Overlay {
public:
    Overlay();
    ~Overlay();

    bool initialize(int screen_w = 0, int screen_h = 0);
    void shutdown();
    void render(const OverlayState& state);
    void toggle_visibility();
    bool is_visible() const { return visible_; }
    void process_messages();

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
    ID2D1SolidColorBrush* brush_boost_bg_ = nullptr;
    ID2D1SolidColorBrush* brush_panel_ = nullptr;
    ID2D1SolidColorBrush* brush_border_ = nullptr;

    // Text formats
    IDWriteTextFormat* fmt_title_ = nullptr;
    IDWriteTextFormat* fmt_large_ = nullptr;
    IDWriteTextFormat* fmt_body_ = nullptr;
    IDWriteTextFormat* fmt_small_ = nullptr;
    IDWriteTextFormat* fmt_mono_ = nullptr;
    IDWriteTextFormat* fmt_mono_large_ = nullptr;

    bool create_window(int w, int h);
    bool create_resources();
    void discard_resources();

    void draw_header(const OverlayState& state, float x, float y, float w);
    void draw_action_panel(const OverlayState& state, float x, float y, float w);
    void draw_boost_meter(const OverlayState& state, float cx, float cy, float radius);
    void draw_speed_panel(const OverlayState& state, float x, float y, float w);
    void draw_status_flags(const OverlayState& state, float x, float y, float w);
    void draw_input_display(const OverlayState& state, float x, float y, float w);
    void draw_bar(float x, float y, float w, float h, float fill, ID2D1SolidColorBrush* color);
    void draw_text(const wchar_t* text, IDWriteTextFormat* fmt, float x, float y, float w, float h, ID2D1SolidColorBrush* brush);

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
#endif
    bool visible_ = true;
    int width_ = 280;
    int height_ = 520;
};

} // namespace kumori
