#include "overlay/overlay.h"
#include <cstdio>
#include <cwchar>
#include <cmath>

#ifdef _WIN32

namespace kumori {

static const wchar_t* action_name(Action a) {
    switch (a) {
    case Action::Kickoff:        return L"KICKOFF";
    case Action::Attack:         return L"ATTACK";
    case Action::AerialShot:     return L"AERIAL";
    case Action::Dribble:        return L"DRIBBLE";
    case Action::FlickShot:      return L"FLICK";
    case Action::CeilingShot:    return L"CEILING SHOT";
    case Action::DoubleTap:      return L"DOUBLE TAP";
    case Action::FlipResetShot:  return L"FLIP RESET";
    case Action::Defend:         return L"DEFEND";
    case Action::AerialClear:    return L"AERIAL CLEAR";
    case Action::Rotate:         return L"ROTATE";
    case Action::GetBoost:       return L"GET BOOST";
    case Action::Shadow:         return L"SHADOW";
    case Action::Challenge:      return L"CHALLENGE";
    case Action::Recover:        return L"RECOVER";
    case Action::Wait:           return L"IDLE";
    }
    return L"???";
}

static D2D1_COLOR_F action_color(Action a) {
    switch (a) {
    case Action::Kickoff:        return {0.13f, 0.83f, 0.93f, 1.f}; // cyan
    case Action::Attack:         return {0.20f, 0.83f, 0.60f, 1.f}; // green
    case Action::AerialShot:     return {0.98f, 0.75f, 0.14f, 1.f}; // yellow
    case Action::Dribble:        return {0.20f, 0.83f, 0.60f, 1.f};
    case Action::FlickShot:      return {0.98f, 0.75f, 0.14f, 1.f};
    case Action::CeilingShot:    return {0.55f, 0.36f, 0.96f, 1.f}; // purple
    case Action::DoubleTap:      return {0.55f, 0.36f, 0.96f, 1.f};
    case Action::FlipResetShot:  return {0.55f, 0.36f, 0.96f, 1.f};
    case Action::Defend:         return {0.97f, 0.44f, 0.44f, 1.f}; // red
    case Action::AerialClear:    return {0.97f, 0.44f, 0.44f, 1.f};
    case Action::Shadow:         return {0.42f, 0.42f, 0.54f, 1.f}; // dim
    case Action::Rotate:         return {0.42f, 0.42f, 0.54f, 1.f};
    case Action::GetBoost:       return {0.98f, 0.75f, 0.14f, 1.f};
    case Action::Challenge:      return {0.97f, 0.44f, 0.44f, 1.f};
    case Action::Recover:        return {0.13f, 0.83f, 0.93f, 1.f};
    case Action::Wait:           return {0.42f, 0.42f, 0.54f, 1.f};
    }
    return {1.f, 1.f, 1.f, 1.f};
}

Overlay::Overlay() {}
Overlay::~Overlay() { shutdown(); }

bool Overlay::initialize(int screen_w, int screen_h) {
    if (screen_w == 0) screen_w = GetSystemMetrics(SM_CXSCREEN);
    if (screen_h == 0) screen_h = GetSystemMetrics(SM_CYSCREEN);

    if (!create_window(screen_w, screen_h)) return false;
    if (!create_resources()) return false;

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);

    printf("[kumori] overlay initialized (%dx%d)\n", width_, height_);
    printf("[kumori] press INSERT to toggle overlay\n");
    return true;
}

void Overlay::shutdown() {
    discard_resources();
    if (d2d_factory_) { d2d_factory_->Release(); d2d_factory_ = nullptr; }
    if (dwrite_factory_) { dwrite_factory_->Release(); dwrite_factory_ = nullptr; }
    if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
}

bool Overlay::create_window(int screen_w, int screen_h) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"KumoriOverlay";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    // Position: top-right of screen with margin
    int margin = 20;
    int x = screen_w - width_ - margin;
    int y = margin;

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        L"KumoriOverlay", L"kumori",
        WS_POPUP,
        x, y, width_, height_,
        nullptr, nullptr, GetModuleHandle(nullptr), nullptr
    );

    if (!hwnd_) return false;

    // Make window click-through and semi-transparent
    SetLayeredWindowAttributes(hwnd_, RGB(0, 0, 0), 0, LWA_COLORKEY);

    return true;
}

bool Overlay::create_resources() {
    HRESULT hr;

    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2d_factory_);
    if (FAILED(hr)) return false;

    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dwrite_factory_));
    if (FAILED(hr)) return false;

    D2D1_RENDER_TARGET_PROPERTIES rt_props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
    );

    D2D1_HWND_RENDER_TARGET_PROPERTIES hwnd_props = D2D1::HwndRenderTargetProperties(
        hwnd_, D2D1::SizeU(width_, height_)
    );

    hr = d2d_factory_->CreateHwndRenderTarget(rt_props, hwnd_props, &render_target_);
    if (FAILED(hr)) return false;

    render_target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    // Create brushes
    render_target_->CreateSolidColorBrush({0.047f, 0.047f, 0.078f, 0.92f}, &brush_bg_);
    render_target_->CreateSolidColorBrush({0.55f, 0.36f, 0.96f, 1.f}, &brush_accent_);
    render_target_->CreateSolidColorBrush({0.78f, 0.78f, 0.85f, 1.f}, &brush_text_);
    render_target_->CreateSolidColorBrush({0.42f, 0.42f, 0.54f, 1.f}, &brush_dim_);
    render_target_->CreateSolidColorBrush({0.20f, 0.83f, 0.60f, 1.f}, &brush_green_);
    render_target_->CreateSolidColorBrush({0.98f, 0.75f, 0.14f, 1.f}, &brush_yellow_);
    render_target_->CreateSolidColorBrush({0.97f, 0.44f, 0.44f, 1.f}, &brush_red_);
    render_target_->CreateSolidColorBrush({0.13f, 0.83f, 0.93f, 1.f}, &brush_cyan_);
    render_target_->CreateSolidColorBrush({0.10f, 0.10f, 0.16f, 0.8f}, &brush_boost_bg_);
    render_target_->CreateSolidColorBrush({0.07f, 0.07f, 0.12f, 0.95f}, &brush_panel_);
    render_target_->CreateSolidColorBrush({0.17f, 0.17f, 0.27f, 0.6f}, &brush_border_);

    // Create text formats
    dwrite_factory_->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 16.f, L"en-us", &fmt_title_);

    dwrite_factory_->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 22.f, L"en-us", &fmt_large_);

    dwrite_factory_->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_REGULAR, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 12.f, L"en-us", &fmt_body_);

    dwrite_factory_->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_REGULAR, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 10.f, L"en-us", &fmt_small_);

    dwrite_factory_->CreateTextFormat(L"Consolas", nullptr,
        DWRITE_FONT_WEIGHT_REGULAR, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 11.f, L"en-us", &fmt_mono_);

    dwrite_factory_->CreateTextFormat(L"Consolas", nullptr,
        DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 18.f, L"en-us", &fmt_mono_large_);

    if (fmt_title_) fmt_title_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_large_) fmt_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (fmt_body_) fmt_body_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_small_) fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_mono_) fmt_mono_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_mono_large_) fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

    return true;
}

void Overlay::discard_resources() {
    auto release = [](auto*& p) { if (p) { p->Release(); p = nullptr; } };
    release(brush_bg_); release(brush_accent_); release(brush_text_);
    release(brush_dim_); release(brush_green_); release(brush_yellow_);
    release(brush_red_); release(brush_cyan_); release(brush_boost_bg_);
    release(brush_panel_); release(brush_border_);
    release(fmt_title_); release(fmt_large_); release(fmt_body_);
    release(fmt_small_); release(fmt_mono_); release(fmt_mono_large_);
    release(render_target_);
}

void Overlay::toggle_visibility() {
    visible_ = !visible_;
    ShowWindow(hwnd_, visible_ ? SW_SHOW : SW_HIDE);
}

void Overlay::process_messages() {
    MSG msg;
    while (PeekMessage(&msg, hwnd_, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void Overlay::render(const OverlayState& state) {
    if (!render_target_ || !visible_) return;

    render_target_->BeginDraw();
    render_target_->Clear({0.f, 0.f, 0.f, 0.f}); // transparent background

    float pad = 12.f;
    float w = static_cast<float>(width_);
    float h = static_cast<float>(height_);
    float inner_w = w - pad * 2.f;

    // Main background panel with rounded corners
    D2D1_ROUNDED_RECT bg_rect = {{0, 0, w, h}, 10.f, 10.f};
    render_target_->FillRoundedRectangle(bg_rect, brush_bg_);
    render_target_->DrawRoundedRectangle(bg_rect, brush_border_, 1.f);

    float y = pad;

    // Header
    draw_header(state, pad, y, inner_w);
    y += 36.f;

    // Separator line
    render_target_->DrawLine({pad, y}, {w - pad, y}, brush_border_, 1.f);
    y += 8.f;

    // Action panel (the big one)
    draw_action_panel(state, pad, y, inner_w);
    y += 80.f;

    // Boost meter
    float boost_cx = w * 0.5f;
    float boost_cy = y + 55.f;
    draw_boost_meter(state, boost_cx, boost_cy, 48.f);
    y += 120.f;

    // Speed panel
    draw_speed_panel(state, pad, y, inner_w);
    y += 52.f;

    // Status flags
    draw_status_flags(state, pad, y, inner_w);
    y += 44.f;

    // Separator
    render_target_->DrawLine({pad, y}, {w - pad, y}, brush_border_, 1.f);
    y += 8.f;

    // Input display
    draw_input_display(state, pad, y, inner_w);

    render_target_->EndDraw();
}

void Overlay::draw_header(const OverlayState& state, float x, float y, float w) {
    // Title
    draw_text(L"kumori-rl", fmt_title_, x, y, 100.f, 20.f, brush_accent_);

    // Score
    wchar_t score[32];
    swprintf(score, 32, L"%d — %d", state.our_score, state.their_score);
    float score_x = x + w - 60.f;
    draw_text(score, fmt_title_, score_x, y, 60.f, 20.f, brush_text_);

    // Game time
    int mins = static_cast<int>(state.game_time) / 60;
    int secs = static_cast<int>(state.game_time) % 60;
    wchar_t time_str[16];
    swprintf(time_str, 16, L"%d:%02d", mins, secs);
    draw_text(time_str, fmt_mono_, x + w * 0.5f - 20.f, y + 2.f, 40.f, 16.f, brush_dim_);

    // Version tag
    draw_text(L"v1.0", fmt_small_, x + 80.f, y + 4.f, 30.f, 14.f, brush_dim_);
}

void Overlay::draw_action_panel(const OverlayState& state, float x, float y, float w) {
    // Label
    draw_text(L"ACTION", fmt_small_, x, y, w, 14.f, brush_dim_);
    y += 14.f;

    // Action name in accent color
    const wchar_t* aname = action_name(state.current_action);
    D2D1_COLOR_F acol = action_color(state.current_action);

    ID2D1SolidColorBrush* action_brush = nullptr;
    render_target_->CreateSolidColorBrush(acol, &action_brush);
    if (action_brush) {
        draw_text(aname, fmt_large_, x, y, w, 28.f, action_brush);
        action_brush->Release();
    }
    y += 28.f;

    // Mechanic name
    wchar_t mech[64];
    mbstowcs(mech, state.mechanic_name, 63);
    mech[63] = 0;
    draw_text(mech, fmt_mono_, x, y + 2.f, w, 14.f, brush_dim_);

    // Urgency and confidence bars
    y += 18.f;
    draw_text(L"URG", fmt_small_, x, y, 24.f, 12.f, brush_dim_);
    draw_bar(x + 28.f, y + 1.f, (w - 28.f) * 0.45f, 10.f, state.urgency,
             state.urgency > 0.7f ? brush_red_ : (state.urgency > 0.4f ? brush_yellow_ : brush_green_));

    float cx = x + w * 0.52f;
    draw_text(L"CNF", fmt_small_, cx, y, 24.f, 12.f, brush_dim_);
    draw_bar(cx + 28.f, y + 1.f, (w - 28.f) * 0.45f, 10.f, state.confidence,
             state.confidence > 0.7f ? brush_green_ : (state.confidence > 0.4f ? brush_yellow_ : brush_red_));
}

void Overlay::draw_boost_meter(const OverlayState& state, float cx, float cy, float radius) {
    // Background circle
    D2D1_ELLIPSE bg_ellipse = {{cx, cy}, radius, radius};
    render_target_->FillEllipse(bg_ellipse, brush_boost_bg_);
    render_target_->DrawEllipse(bg_ellipse, brush_border_, 1.5f);

    // Boost arc
    float fill = state.boost / 100.f;
    if (fill > 0.01f) {
        // Draw as a series of small arcs (approximate)
        float start_angle = -90.f; // top
        float sweep = fill * 360.f;
        float inner_r = radius - 6.f;

        ID2D1SolidColorBrush* boost_brush = brush_yellow_;
        if (state.boost > 70.f) boost_brush = brush_green_;
        else if (state.boost < 25.f) boost_brush = brush_red_;

        // Draw arc segments
        for (float a = 0.f; a < sweep; a += 3.f) {
            float rad1 = (start_angle + a) * 3.14159f / 180.f;
            float rad2 = (start_angle + a + 4.f) * 3.14159f / 180.f;
            if (a + 3.f > sweep) rad2 = (start_angle + sweep) * 3.14159f / 180.f;

            D2D1_POINT_2F p1 = {cx + cosf(rad1) * inner_r, cy + sinf(rad1) * inner_r};
            D2D1_POINT_2F p2 = {cx + cosf(rad2) * inner_r, cy + sinf(rad2) * inner_r};
            render_target_->DrawLine(p1, p2, boost_brush, 5.f);
        }
    }

    // Boost number in center
    wchar_t boost_str[8];
    swprintf(boost_str, 8, L"%d", static_cast<int>(state.boost));
    draw_text(boost_str, fmt_mono_large_, cx - 20.f, cy - 12.f, 40.f, 24.f,
              state.boost > 70.f ? brush_green_ : (state.boost < 25.f ? brush_red_ : brush_yellow_));

    // Label below
    draw_text(L"BOOST", fmt_small_, cx - 18.f, cy + 14.f, 36.f, 12.f, brush_dim_);
}

void Overlay::draw_speed_panel(const OverlayState& state, float x, float y, float w) {
    // Speed
    draw_text(L"SPEED", fmt_small_, x, y, 40.f, 12.f, brush_dim_);
    wchar_t spd[16];
    swprintf(spd, 16, L"%.0f", state.speed);
    draw_text(spd, fmt_mono_large_, x, y + 12.f, 80.f, 22.f, brush_cyan_);
    draw_text(L"uu/s", fmt_small_, x + 56.f, y + 20.f, 30.f, 12.f, brush_dim_);

    // Ball distance
    float bx = x + w * 0.5f;
    draw_text(L"BALL", fmt_small_, bx, y, 40.f, 12.f, brush_dim_);
    wchar_t bdist[16];
    swprintf(bdist, 16, L"%.0f", state.ball_dist);
    draw_text(bdist, fmt_mono_large_, bx, y + 12.f, 80.f, 22.f, brush_text_);
    draw_text(L"uu", fmt_small_, bx + 56.f, y + 20.f, 20.f, 12.f, brush_dim_);

    // Reaction time
    float rx_x = x + w - 60.f;
    draw_text(L"REACT", fmt_small_, rx_x, y, 50.f, 12.f, brush_dim_);
    wchar_t rms[16];
    swprintf(rms, 16, L"%.0fms", state.reaction_ms);
    draw_text(rms, fmt_mono_, rx_x, y + 14.f, 55.f, 14.f, brush_dim_);
}

void Overlay::draw_status_flags(const OverlayState& state, float x, float y, float w) {
    struct Flag {
        const wchar_t* label;
        bool active;
        ID2D1SolidColorBrush* on_color;
    };

    Flag flags[] = {
        {L"GND",   state.on_ground,  brush_green_},
        {L"FLIP",  state.has_flip,   brush_cyan_},
        {L"SSN",   state.supersonic, brush_yellow_},
        {L"KICK",  state.is_kickoff, brush_red_},
    };

    float chip_w = (w - 12.f) / 4.f;
    for (int i = 0; i < 4; i++) {
        float cx = x + i * (chip_w + 4.f);
        D2D1_ROUNDED_RECT chip = {{cx, y, cx + chip_w, y + 28.f}, 4.f, 4.f};

        if (flags[i].active) {
            // Filled chip
            ID2D1SolidColorBrush* fill = nullptr;
            D2D1_COLOR_F col = {0.f, 0.f, 0.f, 0.3f};
            if (flags[i].on_color == brush_green_) col = {0.20f, 0.83f, 0.60f, 0.15f};
            else if (flags[i].on_color == brush_cyan_) col = {0.13f, 0.83f, 0.93f, 0.15f};
            else if (flags[i].on_color == brush_yellow_) col = {0.98f, 0.75f, 0.14f, 0.15f};
            else if (flags[i].on_color == brush_red_) col = {0.97f, 0.44f, 0.44f, 0.15f};
            render_target_->CreateSolidColorBrush(col, &fill);
            if (fill) {
                render_target_->FillRoundedRectangle(chip, fill);
                fill->Release();
            }
            render_target_->DrawRoundedRectangle(chip, flags[i].on_color, 1.f);
            if (fmt_small_) {
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                draw_text(flags[i].label, fmt_small_, cx, y + 7.f, chip_w, 14.f, flags[i].on_color);
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            }
        } else {
            render_target_->DrawRoundedRectangle(chip, brush_border_, 1.f);
            if (fmt_small_) {
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                draw_text(flags[i].label, fmt_small_, cx, y + 7.f, chip_w, 14.f, brush_dim_);
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            }
        }
    }
}

void Overlay::draw_input_display(const OverlayState& state, float x, float y, float w) {
    draw_text(L"INPUT", fmt_small_, x, y, 40.f, 12.f, brush_dim_);
    y += 14.f;

    const auto& inp = state.input;
    float col1 = x;
    float col2 = x + w * 0.5f;

    // Throttle bar
    draw_text(L"THR", fmt_small_, col1, y, 24.f, 12.f, brush_dim_);
    float thr_fill = (inp.throttle + 1.f) * 0.5f; // -1..1 → 0..1
    draw_bar(col1 + 28.f, y + 1.f, w * 0.4f - 28.f, 9.f, thr_fill,
             inp.throttle > 0.f ? brush_green_ : brush_red_);

    // Steer bar
    draw_text(L"STR", fmt_small_, col2, y, 24.f, 12.f, brush_dim_);
    float str_fill = (inp.steer + 1.f) * 0.5f;
    draw_bar(col2 + 28.f, y + 1.f, w * 0.4f - 28.f, 9.f, str_fill, brush_cyan_);

    y += 16.f;

    // Button states
    struct Btn { const wchar_t* label; bool on; ID2D1SolidColorBrush* col; };
    Btn btns[] = {
        {L"JUMP",  inp.jump,      brush_green_},
        {L"BOOST", inp.boost,     brush_yellow_},
        {L"SLIDE", inp.handbrake, brush_cyan_},
    };

    float btn_w = (w - 8.f) / 3.f;
    for (int i = 0; i < 3; i++) {
        float bx = x + i * (btn_w + 4.f);
        D2D1_ROUNDED_RECT br = {{bx, y, bx + btn_w, y + 20.f}, 3.f, 3.f};

        if (btns[i].on) {
            ID2D1SolidColorBrush* fill = nullptr;
            D2D1_COLOR_F fc = {0.f, 0.f, 0.f, 0.2f};
            if (btns[i].col == brush_green_) fc = {0.20f, 0.83f, 0.60f, 0.25f};
            else if (btns[i].col == brush_yellow_) fc = {0.98f, 0.75f, 0.14f, 0.25f};
            else if (btns[i].col == brush_cyan_) fc = {0.13f, 0.83f, 0.93f, 0.25f};
            render_target_->CreateSolidColorBrush(fc, &fill);
            if (fill) { render_target_->FillRoundedRectangle(br, fill); fill->Release(); }
            render_target_->DrawRoundedRectangle(br, btns[i].col, 1.f);
            fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            draw_text(btns[i].label, fmt_small_, bx, y + 4.f, btn_w, 12.f, btns[i].col);
            fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        } else {
            render_target_->DrawRoundedRectangle(br, brush_border_, 1.f);
            fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            draw_text(btns[i].label, fmt_small_, bx, y + 4.f, btn_w, 12.f, brush_dim_);
            fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        }
    }
}

void Overlay::draw_bar(float x, float y, float w, float h, float fill, ID2D1SolidColorBrush* color) {
    fill = std::clamp(fill, 0.f, 1.f);
    D2D1_ROUNDED_RECT bg = {{x, y, x + w, y + h}, 3.f, 3.f};
    render_target_->FillRoundedRectangle(bg, brush_boost_bg_);

    if (fill > 0.01f) {
        D2D1_ROUNDED_RECT fg = {{x, y, x + w * fill, y + h}, 3.f, 3.f};
        render_target_->FillRoundedRectangle(fg, color);
    }
}

void Overlay::draw_text(const wchar_t* text, IDWriteTextFormat* fmt,
                        float x, float y, float w, float h, ID2D1SolidColorBrush* brush) {
    if (!fmt || !brush) return;
    D2D1_RECT_F rect = {x, y, x + w, y + h};
    render_target_->DrawText(text, static_cast<UINT32>(wcslen(text)), fmt, rect, brush);
}

LRESULT CALLBACK Overlay::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

} // namespace kumori

#else // !_WIN32

namespace kumori {
Overlay::Overlay() {}
Overlay::~Overlay() {}
bool Overlay::initialize(int, int) { return false; }
void Overlay::shutdown() {}
void Overlay::render(const OverlayState&) {}
void Overlay::toggle_visibility() {}
void Overlay::process_messages() {}
}

#endif
