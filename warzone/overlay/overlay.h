#pragma once
#include "config/settings.h"
#include "math/vec.h"
#include <string>
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

namespace kumori::wz {

class Overlay {
public:
    bool create(const std::string& target_window);
    void destroy();
    bool begin_frame();
    void end_frame();
    bool is_valid() const { return hwnd_ != nullptr; }

    void draw_line(float x1, float y1, float x2, float y2,
                   const Color& color, float thickness = 1.f);
    void draw_rect(float x, float y, float w, float h,
                   const Color& color, float thickness = 1.f);
    void draw_filled_rect(float x, float y, float w, float h,
                          const Color& color);
    void draw_circle(float cx, float cy, float radius,
                     const Color& color, float thickness = 1.f, int segments = 32);
    void draw_filled_circle(float cx, float cy, float radius,
                            const Color& color, int segments = 32);
    void draw_text(float x, float y, const std::string& text,
                   const Color& color, float size = 14.f);

    int width() const { return width_; }
    int height() const { return height_; }

private:
    HWND hwnd_ = nullptr;
    HWND target_hwnd_ = nullptr;
    int width_ = 1920;
    int height_ = 1080;

    // D3D11
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGISwapChain* swap_chain_ = nullptr;
    ID3D11RenderTargetView* render_target_ = nullptr;

    bool create_window(const std::string& target_window);
    bool create_d3d();
    void cleanup_d3d();
    void update_window_pos();

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    // Simple vertex for line/rect drawing
    struct Vertex {
        float x, y;
        float r, g, b, a;
    };

    ID3D11Buffer* vertex_buffer_ = nullptr;
    ID3D11VertexShader* vertex_shader_ = nullptr;
    ID3D11PixelShader* pixel_shader_ = nullptr;
    ID3D11InputLayout* input_layout_ = nullptr;
    ID3D11BlendState* blend_state_ = nullptr;

    bool create_pipeline();
    void draw_vertices(const Vertex* verts, int count, D3D11_PRIMITIVE_TOPOLOGY topo);
};

} // namespace kumori::wz
