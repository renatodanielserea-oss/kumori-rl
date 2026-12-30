#include "overlay/overlay.h"
#include <dwmapi.h>
#include <d3dcompiler.h>
#include <cmath>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dwmapi.lib")

namespace kumori::wz {

static const char* SHADER_SRC = R"(
struct VS_INPUT {
    float2 pos : POSITION;
    float4 col : COLOR;
};
struct PS_INPUT {
    float4 pos : SV_POSITION;
    float4 col : COLOR;
};
cbuffer ScreenSize : register(b0) {
    float2 screen;
    float2 pad;
};
PS_INPUT VS(VS_INPUT input) {
    PS_INPUT output;
    output.pos = float4(
        input.pos.x / screen.x * 2.0 - 1.0,
        1.0 - input.pos.y / screen.y * 2.0,
        0.0, 1.0
    );
    output.col = input.col;
    return output;
}
float4 PS(PS_INPUT input) : SV_TARGET {
    return input.col;
}
)";

LRESULT CALLBACK Overlay::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

bool Overlay::create(const std::string& target_window) {
    if (!create_window(target_window)) return false;
    if (!create_d3d()) return false;
    if (!create_pipeline()) return false;
    return true;
}

void Overlay::destroy() {
    cleanup_d3d();
    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

bool Overlay::create_window(const std::string& target_window) {
    target_hwnd_ = FindWindowA(nullptr, target_window.c_str());
    if (!target_hwnd_) return false;

    RECT rc;
    GetClientRect(target_hwnd_, &rc);
    width_ = rc.right - rc.left;
    height_ = rc.bottom - rc.top;

    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "kumori_overlay";
    RegisterClassExA(&wc);

    hwnd_ = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        wc.lpszClassName, "",
        WS_POPUP,
        0, 0, width_, height_,
        nullptr, nullptr, wc.hInstance, nullptr
    );
    if (!hwnd_) return false;

    // Make window click-through and transparent
    SetLayeredWindowAttributes(hwnd_, RGB(0, 0, 0), 0, LWA_COLORKEY);
    MARGINS margins = {-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(hwnd_, &margins);

    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    UpdateWindow(hwnd_);

    update_window_pos();
    return true;
}

void Overlay::update_window_pos() {
    if (!target_hwnd_ || !hwnd_) return;

    RECT rc;
    GetWindowRect(target_hwnd_, &rc);
    SetWindowPos(hwnd_, HWND_TOPMOST,
                 rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
                 SWP_NOACTIVATE);
}

bool Overlay::create_d3d() {
    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount = 1;
    scd.BufferDesc.Width = width_;
    scd.BufferDesc.Height = height_;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 0;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hwnd_;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL fl;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
        0, nullptr, 0,
        D3D11_SDK_VERSION, &scd,
        &swap_chain_, &device_, &fl, &context_
    );
    if (FAILED(hr)) return false;

    ID3D11Texture2D* back_buffer = nullptr;
    swap_chain_->GetBuffer(0, __uuidof(ID3D11Texture2D),
                           reinterpret_cast<void**>(&back_buffer));
    device_->CreateRenderTargetView(back_buffer, nullptr, &render_target_);
    back_buffer->Release();

    return true;
}

bool Overlay::create_pipeline() {
    // Compile shaders
    ID3DBlob* vs_blob = nullptr;
    ID3DBlob* ps_blob = nullptr;
    ID3DBlob* err_blob = nullptr;

    HRESULT hr = D3DCompile(SHADER_SRC, strlen(SHADER_SRC), nullptr, nullptr,
                            nullptr, "VS", "vs_5_0", 0, 0, &vs_blob, &err_blob);
    if (FAILED(hr)) return false;

    hr = D3DCompile(SHADER_SRC, strlen(SHADER_SRC), nullptr, nullptr,
                    nullptr, "PS", "ps_5_0", 0, 0, &ps_blob, &err_blob);
    if (FAILED(hr)) { vs_blob->Release(); return false; }

    device_->CreateVertexShader(vs_blob->GetBufferPointer(),
                                vs_blob->GetBufferSize(), nullptr, &vertex_shader_);
    device_->CreatePixelShader(ps_blob->GetBufferPointer(),
                               ps_blob->GetBufferSize(), nullptr, &pixel_shader_);

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    device_->CreateInputLayout(layout, 2, vs_blob->GetBufferPointer(),
                               vs_blob->GetBufferSize(), &input_layout_);

    vs_blob->Release();
    ps_blob->Release();

    // Create dynamic vertex buffer
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(Vertex) * 65536;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device_->CreateBuffer(&bd, nullptr, &vertex_buffer_);

    // Screen size constant buffer
    float screen_data[4] = {static_cast<float>(width_),
                            static_cast<float>(height_), 0.f, 0.f};
    D3D11_BUFFER_DESC cbd{};
    cbd.Usage = D3D11_USAGE_DEFAULT;
    cbd.ByteWidth = 16;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SUBRESOURCE_DATA init{};
    init.pSysMem = screen_data;
    ID3D11Buffer* cb = nullptr;
    device_->CreateBuffer(&cbd, &init, &cb);
    context_->VSSetConstantBuffers(0, 1, &cb);
    if (cb) cb->Release();

    // Alpha blend state
    D3D11_BLEND_DESC bld{};
    bld.RenderTarget[0].BlendEnable = TRUE;
    bld.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bld.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bld.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bld.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bld.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bld.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bld.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device_->CreateBlendState(&bld, &blend_state_);

    return true;
}

void Overlay::cleanup_d3d() {
    if (blend_state_)    { blend_state_->Release();    blend_state_ = nullptr; }
    if (input_layout_)   { input_layout_->Release();   input_layout_ = nullptr; }
    if (pixel_shader_)   { pixel_shader_->Release();   pixel_shader_ = nullptr; }
    if (vertex_shader_)  { vertex_shader_->Release();  vertex_shader_ = nullptr; }
    if (vertex_buffer_)  { vertex_buffer_->Release();  vertex_buffer_ = nullptr; }
    if (render_target_)  { render_target_->Release();  render_target_ = nullptr; }
    if (swap_chain_)     { swap_chain_->Release();     swap_chain_ = nullptr; }
    if (context_)        { context_->Release();        context_ = nullptr; }
    if (device_)         { device_->Release();         device_ = nullptr; }
}

bool Overlay::begin_frame() {
    update_window_pos();

    MSG msg;
    while (PeekMessageA(&msg, hwnd_, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
        if (msg.message == WM_QUIT) return false;
    }

    float clear[4] = {0.f, 0.f, 0.f, 0.f};
    context_->OMSetRenderTargets(1, &render_target_, nullptr);
    context_->ClearRenderTargetView(render_target_, clear);

    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(width_);
    vp.Height = static_cast<float>(height_);
    vp.MaxDepth = 1.f;
    context_->RSSetViewports(1, &vp);

    context_->IASetInputLayout(input_layout_);
    context_->VSSetShader(vertex_shader_, nullptr, 0);
    context_->PSSetShader(pixel_shader_, nullptr, 0);

    float blend_factor[4] = {0.f, 0.f, 0.f, 0.f};
    context_->OMSetBlendState(blend_state_, blend_factor, 0xFFFFFFFF);

    return true;
}

void Overlay::end_frame() {
    swap_chain_->Present(1, 0);
}

void Overlay::draw_vertices(const Vertex* verts, int count,
                            D3D11_PRIMITIVE_TOPOLOGY topo) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    context_->Map(vertex_buffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, verts, count * sizeof(Vertex));
    context_->Unmap(vertex_buffer_, 0);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context_->IASetVertexBuffers(0, 1, &vertex_buffer_, &stride, &offset);
    context_->IASetPrimitiveTopology(topo);
    context_->Draw(count, 0);
}

void Overlay::draw_line(float x1, float y1, float x2, float y2,
                        const Color& c, float thickness) {
    // Simple line as two triangles forming a quad
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;

    float nx = -dy / len * thickness * 0.5f;
    float ny =  dx / len * thickness * 0.5f;

    Vertex verts[6] = {
        {x1 + nx, y1 + ny, c.r, c.g, c.b, c.a},
        {x2 + nx, y2 + ny, c.r, c.g, c.b, c.a},
        {x1 - nx, y1 - ny, c.r, c.g, c.b, c.a},
        {x1 - nx, y1 - ny, c.r, c.g, c.b, c.a},
        {x2 + nx, y2 + ny, c.r, c.g, c.b, c.a},
        {x2 - nx, y2 - ny, c.r, c.g, c.b, c.a},
    };
    draw_vertices(verts, 6, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void Overlay::draw_rect(float x, float y, float w, float h,
                        const Color& c, float thickness) {
    draw_line(x, y, x + w, y, c, thickness);
    draw_line(x + w, y, x + w, y + h, c, thickness);
    draw_line(x + w, y + h, x, y + h, c, thickness);
    draw_line(x, y + h, x, y, c, thickness);
}

void Overlay::draw_filled_rect(float x, float y, float w, float h,
                               const Color& c) {
    Vertex verts[6] = {
        {x,     y,     c.r, c.g, c.b, c.a},
        {x + w, y,     c.r, c.g, c.b, c.a},
        {x,     y + h, c.r, c.g, c.b, c.a},
        {x,     y + h, c.r, c.g, c.b, c.a},
        {x + w, y,     c.r, c.g, c.b, c.a},
        {x + w, y + h, c.r, c.g, c.b, c.a},
    };
    draw_vertices(verts, 6, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void Overlay::draw_circle(float cx, float cy, float radius,
                          const Color& c, float thickness, int segments) {
    float step = 6.28318530718f / static_cast<float>(segments);
    for (int i = 0; i < segments; i++) {
        float a1 = step * i;
        float a2 = step * (i + 1);
        draw_line(cx + cosf(a1) * radius, cy + sinf(a1) * radius,
                  cx + cosf(a2) * radius, cy + sinf(a2) * radius,
                  c, thickness);
    }
}

void Overlay::draw_filled_circle(float cx, float cy, float radius,
                                 const Color& c, int segments) {
    std::vector<Vertex> verts;
    float step = 6.28318530718f / static_cast<float>(segments);
    for (int i = 0; i < segments; i++) {
        float a1 = step * i;
        float a2 = step * (i + 1);
        verts.push_back({cx, cy, c.r, c.g, c.b, c.a});
        verts.push_back({cx + cosf(a1) * radius, cy + sinf(a1) * radius,
                        c.r, c.g, c.b, c.a});
        verts.push_back({cx + cosf(a2) * radius, cy + sinf(a2) * radius,
                        c.r, c.g, c.b, c.a});
    }
    draw_vertices(verts.data(), static_cast<int>(verts.size()),
                  D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void Overlay::draw_text(float x, float y, const std::string& text,
                        const Color& c, float size) {
    // Bitmap font rendering placeholder
    // In production, integrate stb_truetype or DirectWrite
    // For now: draw a dot per character as position marker
    float cursor = x;
    for (char ch : text) {
        if (ch == ' ') { cursor += size * 0.4f; continue; }
        draw_filled_rect(cursor, y, size * 0.5f, size * 0.8f,
                        {c.r, c.g, c.b, c.a * 0.8f});
        cursor += size * 0.6f;
    }
}

} // namespace kumori::wz
