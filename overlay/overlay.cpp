#include "overlay/overlay.h"
#include <cstdio>
#include <cwchar>
#include <cmath>
#include <ctime>
#include <algorithm>

#ifdef _WIN32

namespace kumori {

// ── Helpers ──────────────────────────────────────────────────────

static const wchar_t* action_name(Action a) {
    switch (a) {
    case Action::Kickoff:        return L"KICKOFF";
    case Action::Attack:         return L"ATTACK";
    case Action::AerialShot:     return L"AERIAL";
    case Action::Dribble:        return L"DRIBBLE";
    case Action::FlickShot:      return L"FLICK";
    case Action::CeilingShot:    return L"CEILING";
    case Action::DoubleTap:      return L"DBL TAP";
    case Action::FlipResetShot:  return L"FLIP RST";
    case Action::Defend:         return L"DEFEND";
    case Action::AerialClear:    return L"AIR CLR";
    case Action::Rotate:         return L"ROTATE";
    case Action::GetBoost:       return L"BOOST";
    case Action::Shadow:         return L"SHADOW";
    case Action::Challenge:      return L"50/50";
    case Action::Recover:        return L"RECOVER";
    case Action::Wait:           return L"IDLE";
    }
    return L"???";
}

static D2D1_COLOR_F action_color(Action a) {
    switch (a) {
    case Action::Kickoff:        return {0.13f, 0.83f, 0.93f, 1.f};
    case Action::Attack:
    case Action::Dribble:        return {0.20f, 0.83f, 0.60f, 1.f};
    case Action::AerialShot:
    case Action::FlickShot:
    case Action::GetBoost:       return {0.98f, 0.75f, 0.14f, 1.f};
    case Action::CeilingShot:
    case Action::DoubleTap:
    case Action::FlipResetShot:  return {0.55f, 0.36f, 0.96f, 1.f};
    case Action::Defend:
    case Action::AerialClear:
    case Action::Challenge:      return {0.97f, 0.44f, 0.44f, 1.f};
    case Action::Shadow:
    case Action::Rotate:
    case Action::Wait:           return {0.42f, 0.42f, 0.54f, 1.f};
    case Action::Recover:        return {0.13f, 0.83f, 0.93f, 1.f};
    }
    return {1.f, 1.f, 1.f, 1.f};
}

static const wchar_t* tab_names[] = { L"STATUS", L"MECHS", L"HUMAN", L"CONFIG" };

// ── Anti-detection ───────────────────────────────────────────────

void Overlay::randomize_window_class(wchar_t* buf, int len) {
    srand(static_cast<unsigned>(time(nullptr)) ^ GetCurrentProcessId());
    const wchar_t charset[] = L"abcdefghijklmnopqrstuvwxyz";
    for (int i = 0; i < len - 1; i++)
        buf[i] = charset[rand() % 26];
    buf[len - 1] = 0;
}

void Overlay::apply_anti_detection() {
    if (!hwnd_) return;

    // Hide from screen capture / OBS / streaming software
    if (settings_.stream_proof) {
        // WDA_EXCLUDEFROMCAPTURE = 0x11 — hides from PrintScreen, OBS, Discord screenshare
        typedef BOOL(WINAPI* SetWindowDisplayAffinityFn)(HWND, DWORD);
        auto fn = reinterpret_cast<SetWindowDisplayAffinityFn>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowDisplayAffinity"));
        if (fn) {
            fn(hwnd_, 0x11); // WDA_EXCLUDEFROMCAPTURE (Win10 2004+)
        }
    }

    // Remove from Alt+Tab
    LONG_PTR ex_style = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    ex_style |= WS_EX_TOOLWINDOW;
    ex_style &= ~WS_EX_APPWINDOW;
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, ex_style);

    // Set empty title
    SetWindowTextW(hwnd_, L"");
}

// ── Lifecycle ────────────────────────────────────────────────────

Overlay::Overlay() {}
Overlay::~Overlay() { shutdown(); }

bool Overlay::initialize(int screen_w, int screen_h) {
    if (screen_w == 0) screen_w = GetSystemMetrics(SM_CXSCREEN);
    if (screen_h == 0) screen_h = GetSystemMetrics(SM_CYSCREEN);

    if (!create_window(screen_w, screen_h)) return false;
    if (!create_resources()) return false;

    apply_anti_detection();

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);

    printf("[kumori] overlay initialized (%dx%d)\n", width_, height_);
    printf("[kumori] INSERT = toggle | HOME = toggle interact mode\n");
    return true;
}

void Overlay::shutdown() {
    discard_resources();
    if (d2d_factory_) { d2d_factory_->Release(); d2d_factory_ = nullptr; }
    if (dwrite_factory_) { dwrite_factory_->Release(); dwrite_factory_ = nullptr; }
    if (hwnd_) { DestroyWindow(hwnd_); hwnd_ = nullptr; }
}

bool Overlay::create_window(int screen_w, int screen_h) {
    randomize_window_class(wnd_class_name_, 16);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = wnd_class_name_;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    int margin = 20;
    int x = screen_w - width_ - margin;
    int y = margin;

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wnd_class_name_, L"",
        WS_POPUP,
        x, y, width_, height_,
        nullptr, nullptr, GetModuleHandle(nullptr), this
    );

    if (!hwnd_) return false;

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
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    D2D1_HWND_RENDER_TARGET_PROPERTIES hwnd_props = D2D1::HwndRenderTargetProperties(
        hwnd_, D2D1::SizeU(width_, height_));

    hr = d2d_factory_->CreateHwndRenderTarget(rt_props, hwnd_props, &render_target_);
    if (FAILED(hr)) return false;

    render_target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    // Brushes
    auto cb = [&](D2D1_COLOR_F c, ID2D1SolidColorBrush** b) {
        render_target_->CreateSolidColorBrush(c, b);
    };
    cb({0.047f, 0.047f, 0.078f, 0.94f}, &brush_bg_);
    cb({0.55f, 0.36f, 0.96f, 1.f},      &brush_accent_);
    cb({0.80f, 0.80f, 0.88f, 1.f},       &brush_text_);
    cb({0.42f, 0.42f, 0.54f, 1.f},       &brush_dim_);
    cb({0.20f, 0.83f, 0.60f, 1.f},       &brush_green_);
    cb({0.98f, 0.75f, 0.14f, 1.f},       &brush_yellow_);
    cb({0.97f, 0.44f, 0.44f, 1.f},       &brush_red_);
    cb({0.13f, 0.83f, 0.93f, 1.f},       &brush_cyan_);
    cb({0.07f, 0.07f, 0.12f, 0.95f},     &brush_panel_);
    cb({0.17f, 0.17f, 0.27f, 0.5f},      &brush_border_);
    cb({0.55f, 0.36f, 0.96f, 0.25f},     &brush_tab_active_);
    cb({0.30f, 0.30f, 0.44f, 0.15f},     &brush_tab_hover_);
    cb({0.20f, 0.83f, 0.60f, 1.f},       &brush_toggle_on_);
    cb({0.30f, 0.30f, 0.40f, 1.f},       &brush_toggle_off_);
    cb({0.10f, 0.10f, 0.16f, 0.8f},      &brush_slider_bg_);
    cb({0.55f, 0.36f, 0.96f, 0.8f},      &brush_slider_fill_);

    // Text formats
    auto tf = [&](const wchar_t* font, DWRITE_FONT_WEIGHT wt, float size, IDWriteTextFormat** f) {
        dwrite_factory_->CreateTextFormat(font, nullptr, wt,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-us", f);
    };
    tf(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 15.f, &fmt_title_);
    tf(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 20.f, &fmt_large_);
    tf(L"Segoe UI", DWRITE_FONT_WEIGHT_REGULAR, 11.f, &fmt_body_);
    tf(L"Segoe UI", DWRITE_FONT_WEIGHT_REGULAR, 9.5f, &fmt_small_);
    tf(L"Consolas", DWRITE_FONT_WEIGHT_REGULAR, 10.5f, &fmt_mono_);
    tf(L"Consolas", DWRITE_FONT_WEIGHT_BOLD, 17.f, &fmt_mono_large_);
    tf(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, 9.5f, &fmt_tab_);

    if (fmt_title_) fmt_title_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_large_) fmt_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (fmt_body_) fmt_body_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_small_) fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_mono_) fmt_mono_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    if (fmt_mono_large_) fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    if (fmt_tab_) fmt_tab_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

    return true;
}

void Overlay::discard_resources() {
    auto r = [](auto*& p) { if (p) { p->Release(); p = nullptr; } };
    r(brush_bg_); r(brush_accent_); r(brush_text_); r(brush_dim_);
    r(brush_green_); r(brush_yellow_); r(brush_red_); r(brush_cyan_);
    r(brush_panel_); r(brush_border_);
    r(brush_tab_active_); r(brush_tab_hover_);
    r(brush_toggle_on_); r(brush_toggle_off_);
    r(brush_slider_bg_); r(brush_slider_fill_);
    r(fmt_title_); r(fmt_large_); r(fmt_body_); r(fmt_small_);
    r(fmt_mono_); r(fmt_mono_large_); r(fmt_tab_);
    r(render_target_);
}

void Overlay::toggle_visibility() {
    visible_ = !visible_;
    ShowWindow(hwnd_, visible_ ? SW_SHOW : SW_HIDE);
}

void Overlay::toggle_interactable() {
    interactable_ = !interactable_;
    if (!hwnd_) return;

    LONG_PTR style = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    if (interactable_) {
        style &= ~WS_EX_TRANSPARENT;
        style &= ~WS_EX_NOACTIVATE;
    } else {
        style |= WS_EX_TRANSPARENT;
        style |= WS_EX_NOACTIVATE;
    }
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, style);
}

void Overlay::process_messages() {
    MSG msg;
    while (PeekMessage(&msg, hwnd_, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    mouse_clicked_ = false;
}

// ── Render ───────────────────────────────────────────────────────

void Overlay::render(const OverlayState& state) {
    if (!render_target_ || !visible_) return;

    render_target_->BeginDraw();
    render_target_->Clear({0.f, 0.f, 0.f, 0.f});

    float pad = 14.f;
    float w = static_cast<float>(width_);
    float inner = w - pad * 2.f;

    // Background
    D2D1_ROUNDED_RECT bg = {{0, 0, w, static_cast<float>(height_)}, 12.f, 12.f};
    render_target_->FillRoundedRectangle(bg, brush_bg_);
    render_target_->DrawRoundedRectangle(bg, brush_border_, 1.f);

    // Accent line at top
    D2D1_ROUNDED_RECT accent_bar = {{0, 0, w, 3.f}, 2.f, 2.f};
    render_target_->FillRoundedRectangle(accent_bar, brush_accent_);

    float y = pad + 2.f;

    // Header
    y = draw_header(pad, y, inner);

    // Tab bar
    y = draw_tab_bar(pad, y, inner);

    // Active tab content
    switch (active_tab_) {
    case OverlayTab::Status:    y = draw_status_tab(state, pad, y, inner); break;
    case OverlayTab::Mechanics: y = draw_mechanics_tab(pad, y, inner); break;
    case OverlayTab::Humanize:  y = draw_humanize_tab(pad, y, inner); break;
    case OverlayTab::Settings:  y = draw_settings_tab(pad, y, inner); break;
    default: break;
    }

    // Footer hint
    float fy = static_cast<float>(height_) - 18.f;
    const wchar_t* hint = interactable_ ? L"HOME = lock overlay  |  INSERT = hide" :
                                          L"INSERT = hide  |  HOME = unlock";
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    draw_text(hint, fmt_small_, pad, fy, inner, 14.f, brush_dim_);
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

    render_target_->EndDraw();
}

// ── Header ───────────────────────────────────────────────────────

float Overlay::draw_header(float x, float y, float w) {
    draw_text(L"kumori", fmt_title_, x, y, 70.f, 18.f, brush_accent_);
    draw_text(L"rl", fmt_title_, x + 62.f, y, 20.f, 18.f, brush_dim_);

    // Status dot
    D2D1_ELLIPSE dot = {{x + w - 8.f, y + 9.f}, 4.f, 4.f};
    render_target_->FillEllipse(dot, brush_green_);

    draw_text(L"ACTIVE", fmt_small_, x + w - 52.f, y + 3.f, 40.f, 12.f, brush_green_);

    return y + 24.f;
}

// ── Tab Bar ──────────────────────────────────────────────────────

float Overlay::draw_tab_bar(float x, float y, float w) {
    int count = static_cast<int>(OverlayTab::COUNT);
    float tab_w = (w - (count - 1) * 4.f) / count;

    for (int i = 0; i < count; i++) {
        float tx = x + i * (tab_w + 4.f);
        D2D1_ROUNDED_RECT tr = {{tx, y, tx + tab_w, y + 24.f}, 4.f, 4.f};

        bool active = (i == static_cast<int>(active_tab_));
        bool hover = interactable_ && hit_test(tx, y, tab_w, 24.f);

        if (active) {
            render_target_->FillRoundedRectangle(tr, brush_tab_active_);
            render_target_->DrawRoundedRectangle(tr, brush_accent_, 1.f);
            draw_text(tab_names[i], fmt_tab_, tx, y + 5.f, tab_w, 14.f, brush_accent_);
        } else if (hover) {
            render_target_->FillRoundedRectangle(tr, brush_tab_hover_);
            draw_text(tab_names[i], fmt_tab_, tx, y + 5.f, tab_w, 14.f, brush_text_);
        } else {
            draw_text(tab_names[i], fmt_tab_, tx, y + 5.f, tab_w, 14.f, brush_dim_);
        }

        if (interactable_ && mouse_clicked_ && hit_test(tx, y, tab_w, 24.f)) {
            active_tab_ = static_cast<OverlayTab>(i);
        }
    }

    // Separator
    y += 30.f;
    render_target_->DrawLine({x, y}, {x + w, y}, brush_border_, 1.f);
    return y + 8.f;
}

// ── Status Tab ───────────────────────────────────────────────────

float Overlay::draw_status_tab(const OverlayState& state, float x, float y, float w) {
    // Score + time row
    wchar_t score_buf[32];
    swprintf(score_buf, 32, L"%d — %d", state.our_score, state.their_score);
    int mins = static_cast<int>(state.game_time) / 60;
    int secs = static_cast<int>(state.game_time) % 60;
    wchar_t time_buf[16];
    swprintf(time_buf, 16, L"%d:%02d", mins, secs);

    fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    draw_text(score_buf, fmt_mono_large_, x, y, 80.f, 20.f, brush_text_);
    fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    draw_text(time_buf, fmt_mono_, x + w - 40.f, y + 4.f, 40.f, 14.f, brush_dim_);
    y += 26.f;

    // Action
    draw_section_header(L"ACTION", x, y, w);
    y += 14.f;

    const wchar_t* aname = action_name(state.current_action);
    D2D1_COLOR_F acol = action_color(state.current_action);
    ID2D1SolidColorBrush* ab = nullptr;
    render_target_->CreateSolidColorBrush(acol, &ab);
    if (ab) {
        // Action bg highlight
        D2D1_ROUNDED_RECT action_bg = {{x, y, x + w, y + 32.f}, 6.f, 6.f};
        D2D1_COLOR_F abg = acol; abg.a = 0.08f;
        ID2D1SolidColorBrush* abg_brush = nullptr;
        render_target_->CreateSolidColorBrush(abg, &abg_brush);
        if (abg_brush) {
            render_target_->FillRoundedRectangle(action_bg, abg_brush);
            abg_brush->Release();
        }
        render_target_->DrawRoundedRectangle(action_bg, ab, 0.5f);
        draw_text(aname, fmt_large_, x, y + 4.f, w, 24.f, ab);
        ab->Release();
    }
    y += 36.f;

    // Mechanic
    wchar_t mech[64];
    mbstowcs(mech, state.mechanic_name, 63);
    mech[63] = 0;
    draw_text(mech, fmt_mono_, x, y, w, 14.f, brush_dim_);
    y += 18.f;

    // URG / CNF bars
    float half = (w - 8.f) * 0.5f;
    draw_text(L"URG", fmt_small_, x, y, 24.f, 10.f, brush_dim_);
    draw_bar(x + 26.f, y, half - 26.f, 10.f, state.urgency,
             state.urgency > 0.7f ? brush_red_ : (state.urgency > 0.4f ? brush_yellow_ : brush_green_));
    wchar_t urg_txt[8]; swprintf(urg_txt, 8, L"%.0f%%", state.urgency * 100.f);
    draw_text(urg_txt, fmt_small_, x + half - 30.f, y, 30.f, 10.f, brush_dim_);

    float rx = x + half + 8.f;
    draw_text(L"CNF", fmt_small_, rx, y, 24.f, 10.f, brush_dim_);
    draw_bar(rx + 26.f, y, half - 26.f, 10.f, state.confidence,
             state.confidence > 0.7f ? brush_green_ : (state.confidence > 0.4f ? brush_yellow_ : brush_red_));
    wchar_t cnf_txt[8]; swprintf(cnf_txt, 8, L"%.0f%%", state.confidence * 100.f);
    draw_text(cnf_txt, fmt_small_, rx + half - 30.f, y, 30.f, 10.f, brush_dim_);
    y += 18.f;

    // Boost ring
    if (settings_.show_boost_ring) {
        float ring_cx = w * 0.5f + x;
        float ring_cy = y + 48.f;
        draw_boost_ring(ring_cx, ring_cy, 42.f, state.boost);
        y += 104.f;
    }

    // Stats row: SPEED | BALL | REACT
    draw_section_header(L"TELEMETRY", x, y, w);
    y += 14.f;

    float col_w = (w - 8.f) / 3.f;
    struct Stat { const wchar_t* lbl; wchar_t val[16]; ID2D1SolidColorBrush* col; };
    Stat stats[3];
    wcscpy(stats[0].lbl, L"SPEED");
    swprintf(stats[0].val, 16, L"%.0f", state.speed);
    stats[0].col = brush_cyan_;
    wcscpy(stats[1].lbl, L"BALL");
    swprintf(stats[1].val, 16, L"%.0f", state.ball_dist);
    stats[1].col = brush_text_;
    wcscpy(stats[2].lbl, L"REACT");
    swprintf(stats[2].val, 16, L"%.0fms", state.reaction_ms);
    stats[2].col = brush_dim_;

    for (int i = 0; i < 3; i++) {
        float sx = x + i * (col_w + 4.f);
        D2D1_ROUNDED_RECT sb = {{sx, y, sx + col_w, y + 38.f}, 4.f, 4.f};
        render_target_->FillRoundedRectangle(sb, brush_panel_);
        fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        draw_text(stats[i].lbl, fmt_small_, sx, y + 3.f, col_w, 10.f, brush_dim_);
        fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        draw_text(stats[i].val, fmt_mono_, sx, y + 16.f, col_w, 14.f, stats[i].col);
        fmt_mono_large_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    y += 44.f;

    // Flags
    struct Flag { const wchar_t* label; bool on; D2D1_COLOR_F c; };
    Flag flags[] = {
        {L"GND",  state.on_ground,  {0.20f,0.83f,0.60f,1.f}},
        {L"FLIP", state.has_flip,   {0.13f,0.83f,0.93f,1.f}},
        {L"SSN",  state.supersonic, {0.98f,0.75f,0.14f,1.f}},
        {L"KICK", state.is_kickoff, {0.97f,0.44f,0.44f,1.f}},
    };
    float chip_w = (w - 12.f) / 4.f;
    for (int i = 0; i < 4; i++) {
        float cx = x + i * (chip_w + 4.f);
        D2D1_ROUNDED_RECT chip = {{cx, y, cx + chip_w, y + 22.f}, 4.f, 4.f};
        ID2D1SolidColorBrush* fb = nullptr;
        if (flags[i].on) {
            D2D1_COLOR_F fc = flags[i].c; fc.a = 0.12f;
            render_target_->CreateSolidColorBrush(fc, &fb);
            if (fb) { render_target_->FillRoundedRectangle(chip, fb); fb->Release(); }
            render_target_->CreateSolidColorBrush(flags[i].c, &fb);
        } else {
            fb = brush_dim_; fb->AddRef();
            render_target_->DrawRoundedRectangle(chip, brush_border_, 0.5f);
        }
        fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        draw_text(flags[i].label, fmt_small_, cx, y + 5.f, chip_w, 12.f, fb);
        fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        fb->Release();
    }
    y += 28.f;

    // Input display
    if (settings_.show_input_display) {
        draw_section_header(L"INPUT", x, y, w);
        y += 14.f;

        const auto& inp = state.input;
        float half_w = (w - 8.f) * 0.5f;
        draw_text(L"THR", fmt_small_, x, y, 22.f, 10.f, brush_dim_);
        draw_bar(x + 24.f, y, half_w - 24.f, 8.f, (inp.throttle + 1.f) * 0.5f,
                 inp.throttle > 0.f ? brush_green_ : brush_red_);
        draw_text(L"STR", fmt_small_, x + half_w + 8.f, y, 22.f, 10.f, brush_dim_);
        draw_bar(x + half_w + 32.f, y, half_w - 24.f, 8.f, (inp.steer + 1.f) * 0.5f, brush_cyan_);
        y += 14.f;

        struct Btn { const wchar_t* label; bool on; ID2D1SolidColorBrush* c; };
        Btn btns[] = {
            {L"JUMP", inp.jump, brush_green_},
            {L"BOOST", inp.boost, brush_yellow_},
            {L"SLIDE", inp.handbrake, brush_cyan_},
        };
        float btn_w = (w - 8.f) / 3.f;
        for (int i = 0; i < 3; i++) {
            float bx = x + i * (btn_w + 4.f);
            D2D1_ROUNDED_RECT br = {{bx, y, bx + btn_w, y + 18.f}, 3.f, 3.f};
            if (btns[i].on) {
                D2D1_COLOR_F fc; btns[i].c->GetColor(&fc); fc.a = 0.2f;
                ID2D1SolidColorBrush* fill = nullptr;
                render_target_->CreateSolidColorBrush(fc, &fill);
                if (fill) { render_target_->FillRoundedRectangle(br, fill); fill->Release(); }
                render_target_->DrawRoundedRectangle(br, btns[i].c, 1.f);
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                draw_text(btns[i].label, fmt_small_, bx, y + 3.f, btn_w, 12.f, btns[i].c);
            } else {
                render_target_->DrawRoundedRectangle(br, brush_border_, 0.5f);
                fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                draw_text(btns[i].label, fmt_small_, bx, y + 3.f, btn_w, 12.f, brush_dim_);
            }
            fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        }
        y += 24.f;
    }

    return y;
}

// ── Mechanics Tab ────────────────────────────────────────────────

float Overlay::draw_mechanics_tab(float x, float y, float w) {
    draw_section_header(L"MECHANIC TOGGLES", x, y, w);
    y += 16.f;

    struct Toggle { const wchar_t* label; bool* val; };
    Toggle toggles[] = {
        {L"Aerials + Fast Aerials", &settings_.enable_aerials},
        {L"Flip Resets",           &settings_.enable_flip_resets},
        {L"Ceiling Shots",         &settings_.enable_ceiling_shots},
        {L"Double Taps",           &settings_.enable_double_taps},
        {L"Dribble",               &settings_.enable_dribble},
        {L"Flicks (Musty/Breezi)", &settings_.enable_flicks},
        {L"Speed Flips",           &settings_.enable_speed_flips},
        {L"Wave Dashes",           &settings_.enable_wave_dashes},
        {L"Half Flips",            &settings_.enable_half_flips},
    };

    for (auto& t : toggles) {
        draw_toggle(t.label, t.val, x, y, w);
        y += 26.f;
    }

    y += 6.f;
    draw_section_header(L"PLAY STYLE", x, y, w);
    y += 16.f;

    draw_slider(L"Aggression", &settings_.aggression, 0.f, 1.f, x, y, w);
    y += 28.f;

    // Aggression label
    const wchar_t* style_label = settings_.aggression > 0.75f ? L"FULL SEND" :
                                 settings_.aggression > 0.5f  ? L"BALANCED" :
                                 settings_.aggression > 0.25f ? L"CAUTIOUS" : L"PASSIVE";
    ID2D1SolidColorBrush* style_col = settings_.aggression > 0.75f ? brush_red_ :
                                      settings_.aggression > 0.5f  ? brush_yellow_ :
                                      settings_.aggression > 0.25f ? brush_cyan_ : brush_dim_;
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    draw_text(style_label, fmt_small_, x, y, w, 12.f, style_col);
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    y += 16.f;

    return y;
}

// ── Humanize Tab ─────────────────────────────────────────────────

float Overlay::draw_humanize_tab(float x, float y, float w) {
    draw_section_header(L"REACTION TIME", x, y, w);
    y += 16.f;

    draw_slider(L"Base (ms)", &settings_.reaction_time_base, 0.05f, 0.4f, x, y, w);
    y += 28.f;
    draw_slider(L"Variance", &settings_.reaction_time_var, 0.f, 0.15f, x, y, w);
    y += 32.f;

    draw_section_header(L"INPUT HUMANIZATION", x, y, w);
    y += 16.f;

    draw_slider(L"Input Noise", &settings_.input_noise, 0.f, 0.1f, x, y, w);
    y += 28.f;
    draw_slider(L"Steer Smoothing", &settings_.steer_smoothing, 0.01f, 0.5f, x, y, w);
    y += 32.f;

    draw_section_header(L"MISTAKE SIMULATION", x, y, w);
    y += 16.f;

    draw_slider(L"Mistake Rate", &settings_.mistake_chance, 0.f, 0.03f, x, y, w);
    y += 28.f;
    draw_toggle(L"Enable Whiffs", &settings_.enable_whiffs, x, y, w);
    y += 26.f;
    draw_slider(L"Whiff Rate", &settings_.whiff_chance, 0.f, 0.03f, x, y, w);
    y += 28.f;
    draw_slider(L"Boost Waste", &settings_.boost_waste_chance, 0.f, 0.1f, x, y, w);
    y += 28.f;

    return y;
}

// ── Settings Tab ─────────────────────────────────────────────────

float Overlay::draw_settings_tab(float x, float y, float w) {
    draw_section_header(L"OVERLAY", x, y, w);
    y += 16.f;

    draw_slider(L"Opacity", &settings_.opacity, 0.3f, 1.f, x, y, w);
    y += 28.f;

    draw_toggle(L"Show Input Display", &settings_.show_input_display, x, y, w);
    y += 26.f;
    draw_toggle(L"Show Boost Ring", &settings_.show_boost_ring, x, y, w);
    y += 30.f;

    draw_section_header(L"ANTI-DETECTION", x, y, w);
    y += 16.f;

    draw_toggle(L"Stream Proof (OBS/Discord)", &settings_.stream_proof, x, y, w);
    y += 26.f;

    // Info text
    draw_text(L"Stream proof hides the overlay from", fmt_small_, x, y, w, 12.f, brush_dim_);
    y += 12.f;
    draw_text(L"screenshots, OBS, and Discord screenshare.", fmt_small_, x, y, w, 12.f, brush_dim_);
    y += 16.f;
    draw_text(L"Randomized window class + no taskbar entry", fmt_small_, x, y, w, 12.f, brush_dim_);
    y += 12.f;
    draw_text(L"+ no window title = invisible to enumeration.", fmt_small_, x, y, w, 12.f, brush_dim_);
    y += 20.f;

    draw_section_header(L"HOTKEYS", x, y, w);
    y += 16.f;

    draw_text(L"INSERT", fmt_mono_, x, y, 50.f, 12.f, brush_accent_);
    draw_text(L"Toggle overlay visibility", fmt_small_, x + 56.f, y + 1.f, w - 56.f, 12.f, brush_dim_);
    y += 16.f;
    draw_text(L"HOME", fmt_mono_, x, y, 50.f, 12.f, brush_accent_);
    draw_text(L"Toggle interact mode (click tabs/sliders)", fmt_small_, x + 56.f, y + 1.f, w - 56.f, 12.f, brush_dim_);
    y += 16.f;
    draw_text(L"END", fmt_mono_, x, y, 50.f, 12.f, brush_accent_);
    draw_text(L"Emergency kill (stops bot)", fmt_small_, x + 56.f, y + 1.f, w - 56.f, 12.f, brush_dim_);
    y += 16.f;

    return y;
}

// ── Widget Primitives ────────────────────────────────────────────

void Overlay::draw_bar(float x, float y, float w, float h, float fill, ID2D1SolidColorBrush* color) {
    fill = std::clamp(fill, 0.f, 1.f);
    D2D1_ROUNDED_RECT bg = {{x, y, x + w, y + h}, h * 0.5f, h * 0.5f};
    render_target_->FillRoundedRectangle(bg, brush_slider_bg_);
    if (fill > 0.01f) {
        float fw = std::max(h, w * fill);
        D2D1_ROUNDED_RECT fg = {{x, y, x + fw, y + h}, h * 0.5f, h * 0.5f};
        render_target_->FillRoundedRectangle(fg, color);
    }
}

void Overlay::draw_boost_ring(float cx, float cy, float radius, float value) {
    // Background circle
    D2D1_ELLIPSE bg = {{cx, cy}, radius, radius};
    render_target_->FillEllipse(bg, brush_panel_);
    render_target_->DrawEllipse(bg, brush_border_, 1.f);

    float fill = value / 100.f;
    if (fill > 0.01f) {
        float start = -90.f;
        float sweep = fill * 360.f;
        float r = radius - 5.f;

        ID2D1SolidColorBrush* col = brush_yellow_;
        if (value > 70.f) col = brush_green_;
        else if (value < 25.f) col = brush_red_;

        for (float a = 0.f; a < sweep; a += 2.5f) {
            float r1 = (start + a) * 3.14159f / 180.f;
            float r2 = (start + std::min(a + 3.f, sweep)) * 3.14159f / 180.f;
            D2D1_POINT_2F p1 = {cx + cosf(r1) * r, cy + sinf(r1) * r};
            D2D1_POINT_2F p2 = {cx + cosf(r2) * r, cy + sinf(r2) * r};
            render_target_->DrawLine(p1, p2, col, 5.f);
        }
    }

    wchar_t buf[8];
    swprintf(buf, 8, L"%d", static_cast<int>(value));
    ID2D1SolidColorBrush* nc = value > 70.f ? brush_green_ : (value < 25.f ? brush_red_ : brush_yellow_);
    draw_text(buf, fmt_mono_large_, cx - 20.f, cy - 11.f, 40.f, 22.f, nc);
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    draw_text(L"BOOST", fmt_small_, cx - 20.f, cy + 12.f, 40.f, 10.f, brush_dim_);
    fmt_small_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
}

void Overlay::draw_toggle(const wchar_t* label, bool* value, float x, float y, float w) {
    float toggle_w = 32.f;
    float toggle_h = 16.f;
    float tx = x + w - toggle_w;

    // Label
    draw_text(label, fmt_body_, x, y + 1.f, w - toggle_w - 8.f, 14.f, *value ? brush_text_ : brush_dim_);

    // Toggle track
    D2D1_ROUNDED_RECT track = {{tx, y, tx + toggle_w, y + toggle_h}, 8.f, 8.f};
    render_target_->FillRoundedRectangle(track, *value ? brush_toggle_on_ : brush_toggle_off_);

    // Toggle knob
    float knob_x = *value ? tx + toggle_w - toggle_h + 2.f : tx + 2.f;
    D2D1_ELLIPSE knob = {{knob_x + (toggle_h - 4.f) * 0.5f, y + toggle_h * 0.5f},
                          (toggle_h - 4.f) * 0.5f, (toggle_h - 4.f) * 0.5f};
    render_target_->FillEllipse(knob, brush_text_);

    // Click handling
    if (interactable_ && mouse_clicked_ && hit_test(tx - 10.f, y - 2.f, toggle_w + 20.f, toggle_h + 4.f)) {
        *value = !*value;
        if (on_settings_changed_) on_settings_changed_(settings_);

        // Re-apply stream proof if toggled
        if (label[0] == L'S' && label[1] == L't') {
            apply_anti_detection();
        }
    }
}

void Overlay::draw_slider(const wchar_t* label, float* value, float min_val, float max_val,
                          float x, float y, float w) {
    // Label + value
    draw_text(label, fmt_body_, x, y, w * 0.6f, 12.f, brush_text_);

    wchar_t val_str[16];
    if (max_val <= 1.f && min_val >= 0.f && max_val - min_val <= 1.f) {
        if (max_val <= 0.5f)
            swprintf(val_str, 16, L"%.3f", *value);
        else
            swprintf(val_str, 16, L"%.2f", *value);
    } else {
        swprintf(val_str, 16, L"%.0f", *value * 1000.f);
    }
    fmt_mono_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    draw_text(val_str, fmt_mono_, x + w * 0.6f, y, w * 0.4f, 12.f, brush_accent_);
    fmt_mono_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

    y += 14.f;
    float track_h = 6.f;
    float norm = (*value - min_val) / (max_val - min_val);
    norm = std::clamp(norm, 0.f, 1.f);

    // Track
    D2D1_ROUNDED_RECT track = {{x, y, x + w, y + track_h}, 3.f, 3.f};
    render_target_->FillRoundedRectangle(track, brush_slider_bg_);

    // Fill
    float fw = std::max(track_h, w * norm);
    D2D1_ROUNDED_RECT fill = {{x, y, x + fw, y + track_h}, 3.f, 3.f};
    render_target_->FillRoundedRectangle(fill, brush_slider_fill_);

    // Thumb
    float thumb_x = x + w * norm;
    D2D1_ELLIPSE thumb = {{thumb_x, y + track_h * 0.5f}, 5.f, 5.f};
    render_target_->FillEllipse(thumb, brush_accent_);

    // Drag handling
    if (interactable_ && mouse_down_ && hit_test(x - 5.f, y - 8.f, w + 10.f, track_h + 16.f)) {
        float new_norm = static_cast<float>(mouse_x_ - static_cast<int>(x)) / w;
        new_norm = std::clamp(new_norm, 0.f, 1.f);
        *value = min_val + new_norm * (max_val - min_val);
        if (on_settings_changed_) on_settings_changed_(settings_);
    }
}

void Overlay::draw_text(const wchar_t* text, IDWriteTextFormat* fmt,
                        float x, float y, float w, float h, ID2D1SolidColorBrush* brush) {
    if (!fmt || !brush) return;
    D2D1_RECT_F rect = {x, y, x + w, y + h};
    render_target_->DrawText(text, static_cast<UINT32>(wcslen(text)), fmt, rect, brush);
}

void Overlay::draw_section_header(const wchar_t* text, float x, float y, float w) {
    draw_text(text, fmt_small_, x, y, w, 12.f, brush_dim_);
    render_target_->DrawLine({x, y + 13.f}, {x + w, y + 13.f}, brush_border_, 0.5f);
}

bool Overlay::hit_test(float x, float y, float w, float h) {
    return mouse_x_ >= x && mouse_x_ <= x + w && mouse_y_ >= y && mouse_y_ <= y + h;
}

void Overlay::handle_click(int mx, int my) {
    mouse_x_ = mx;
    mouse_y_ = my;
    mouse_clicked_ = true;
}

// ── Window Proc ──────────────────────────────────────────────────

LRESULT CALLBACK Overlay::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Overlay* self = nullptr;

    if (msg == WM_CREATE) {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lp);
        self = reinterpret_cast<Overlay*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<Overlay*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (!self) return DefWindowProc(hwnd, msg, wp, lp);

    switch (msg) {
    case WM_LBUTTONDOWN:
        self->mouse_down_ = true;
        self->mouse_x_ = LOWORD(lp);
        self->mouse_y_ = HIWORD(lp);
        self->mouse_clicked_ = true;
        return 0;
    case WM_LBUTTONUP:
        self->mouse_down_ = false;
        return 0;
    case WM_MOUSEMOVE:
        self->mouse_x_ = LOWORD(lp);
        self->mouse_y_ = HIWORD(lp);
        return 0;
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
void Overlay::toggle_interactable() {}
void Overlay::process_messages() {}
}

#endif
