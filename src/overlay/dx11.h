#pragma once
#include <Windows.h>
#include <d3d11.h>

namespace gfx {

struct Overlay {
    HWND                     hwnd = nullptr;
    ID3D11Device*            dev  = nullptr;
    ID3D11DeviceContext*     ctx  = nullptr;
    IDXGISwapChain*          swap = nullptr;
    ID3D11RenderTargetView*  rtv  = nullptr;
    int w = 0, h = 0;

    bool init();
    void begin_frame();
    void end_frame();
    void shutdown();
    bool pump();
    void set_click_through(bool on);
    void resize(int new_w, int new_h);
    void set_visible(bool visible);
    void move_to(int x, int y, int w, int h);
};

} // namespace gfx
