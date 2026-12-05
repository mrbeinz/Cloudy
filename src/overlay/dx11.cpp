#include "dx11.h"
#include <dwmapi.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return 0;
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}

namespace gfx {

bool Overlay::init() {
    HINSTANCE hi = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hi;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"cloudy_overlay";
    RegisterClassExW(&wc);

    w = GetSystemMetrics(SM_CXSCREEN);
    h = GetSystemMetrics(SM_CYSCREEN);

    hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
        wc.lpszClassName, L"", WS_POPUP,
        0, 0, w, h, nullptr, nullptr, hi, nullptr);
    if (!hwnd) return false;

    MARGINS mg{ -1 };
    DwmExtendFrameIntoClientArea(hwnd, &mg);
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    ShowWindow(hwnd, SW_SHOW);

    // Classic DISCARD swap effect (BLT model) — required for WS_EX_LAYERED
    // overlays. FLIP_DISCARD makes DWM treat the surface as opaque, blacking
    // out the game underneath.
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount                        = 1;
    sd.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow                       = hwnd;
    sd.SampleDesc.Count                   = 1;
    sd.Windowed                           = TRUE;
    sd.SwapEffect                         = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL want[] = { D3D_FEATURE_LEVEL_11_0 };
    D3D_FEATURE_LEVEL got{};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        want, 1, D3D11_SDK_VERSION, &sd,
        &swap, &dev, &got, &ctx);
    if (FAILED(hr)) return false;

    ID3D11Texture2D* bb = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
    dev->CreateRenderTargetView(bb, nullptr, &rtv);
    bb->Release();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(dev, ctx);
    return true;
}

void Overlay::begin_frame() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::Begin("##cloudy_bg", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs |
        ImGuiWindowFlags_NoSavedSettings);
}

void Overlay::end_frame() {
    ImGui::End();
    ImGui::Render();
    float clear[4] = { 0, 0, 0, 0 };
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->ClearRenderTargetView(rtv, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    swap->Present(1, 0);
}

void Overlay::shutdown() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (rtv)  { rtv->Release();  rtv  = nullptr; }
    if (swap) { swap->Release(); swap = nullptr; }
    if (ctx)  { ctx->Release();  ctx  = nullptr; }
    if (dev)  { dev->Release();  dev  = nullptr; }
    if (hwnd) { DestroyWindow(hwnd); hwnd = nullptr; }
}

bool Overlay::pump() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return true;
}

void Overlay::set_click_through(bool on) {
    LONG ex = GetWindowLongW(hwnd, GWL_EXSTYLE);
    if (on) ex |=  WS_EX_TRANSPARENT;
    else    ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongW(hwnd, GWL_EXSTYLE, ex);
}

void Overlay::resize(int new_w, int new_h) {
    if (new_w <= 0 || new_h <= 0) return;
    if (new_w == w && new_h == h) return;
    if (!swap || !ctx || !dev) return;
    // detach the old RTV before resizing buffers
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    if (rtv) { rtv->Release(); rtv = nullptr; }
    HRESULT hr = swap->ResizeBuffers(0, (UINT)new_w, (UINT)new_h,
                                     DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) return;
    ID3D11Texture2D* bb = nullptr;
    if (SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&bb)))) {
        dev->CreateRenderTargetView(bb, nullptr, &rtv);
        bb->Release();
    }
    w = new_w;
    h = new_h;
}

void Overlay::set_visible(bool visible) {
    ShowWindow(hwnd, visible ? SW_SHOWNA : SW_HIDE);
}

void Overlay::move_to(int x, int y, int new_w, int new_h) {
    SetWindowPos(hwnd, HWND_TOPMOST, x, y, new_w, new_h,
                 SWP_NOACTIVATE | SWP_NOSENDCHANGING);
}

} // namespace gfx
