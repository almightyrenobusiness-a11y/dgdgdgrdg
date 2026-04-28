// Hardened D3D11 overlay.
//
// Stealth properties:
//   - Layered + topmost, but excluded from BE / OBS / Windows screen capture
//     via SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE)
//   - Random window class name and title each run (no fingerprintable strings)
//   - Hidden from Alt-Tab and the taskbar via WS_EX_TOOLWINDOW
//   - DWM cloaked off-screen rect when menu is closed (still composites visuals
//     because we use the layered alpha path, not the cloaked frame)
//   - All sensitive APIs resolved through dynapi -> clean IAT
//
// Click-through is toggled by flipping WS_EX_TRANSPARENT.

#include <Windows.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <tchar.h>
#include <random>
#include <string>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "Obfuscate.h"
#include "DynApi.h"
#include "Config.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

extern "C" __declspec(dllimport) int WINAPI ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

extern void RenderESP();
extern void RenderAimOverlay();
extern void RenderMisc();
extern void RenderMenu();
extern void Tick();
extern bool g_running;

static ID3D11Device*           g_dev   = nullptr;
static ID3D11DeviceContext*    g_ctx   = nullptr;
static IDXGISwapChain*         g_swap  = nullptr;
static ID3D11RenderTargetView* g_rtv   = nullptr;
static HWND                    g_hwnd  = nullptr;
int                            g_screenW = 0, g_screenH = 0;

static std::wstring RandomString(int len) {
    static const wchar_t* alpha = L"abcdefghijklmnopqrstuvwxyz0123456789";
    std::random_device rd;
    std::mt19937 g(rd());
    std::uniform_int_distribution<int> d(0, 35);
    std::wstring out;
    for (int i = 0; i < len; ++i) out += alpha[d(g)];
    return out;
}

static void CreateRenderTarget() {
    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    if (back) {
        g_dev->CreateRenderTargetView(back, nullptr, &g_rtv);
        back->Release();
    }
}
static void CleanupRenderTarget() { if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; } }

static bool CreateDeviceD3D(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount        = 2;
    sd.BufferDesc.Format  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow       = hwnd;
    sd.SampleDesc.Count   = 1;
    sd.Windowed           = TRUE;
    sd.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.Flags              = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    D3D_FEATURE_LEVEL fl;
    const D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        fls, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, &fl, &g_ctx) != S_OK)
        return false;
    CreateRenderTarget();
    return true;
}

static void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_swap) { g_swap->Release(); g_swap = nullptr; }
    if (g_ctx)  { g_ctx->Release();  g_ctx  = nullptr; }
    if (g_dev)  { g_dev->Release();  g_dev  = nullptr; }
}

static LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return 1;
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}

int RunOverlay(HINSTANCE hInst) {
    std::wstring cls   = RandomString(10);
    std::wstring title = RandomString(8);

    WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInst, nullptr, nullptr,
                   nullptr, nullptr, cls.c_str(), nullptr };
    RegisterClassExW(&wc);

    g_screenW = GetSystemMetrics(SM_CXSCREEN);
    g_screenH = GetSystemMetrics(SM_CYSCREEN);

    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW,
        wc.lpszClassName, title.c_str(), WS_POPUP,
        0, 0, g_screenW, g_screenH, nullptr, nullptr, hInst, nullptr);

    MARGINS m{ -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(g_hwnd, &m);
    SetLayeredWindowAttributes(g_hwnd, 0, 0xFF, LWA_ALPHA);

    // Hide from BattlEye / OBS / Windows screenshot path.
    if (dynapi::pSetDisplayAffinity)
        dynapi::pSetDisplayAffinity(g_hwnd, WDA_EXCLUDEFROMCAPTURE);

    if (!CreateDeviceD3D(g_hwnd)) { DestroyWindow(g_hwnd); return 1; }
    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;       // no settings file on disk
    io.LogFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);

    MSG msg;
    while (g_running) {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessage(&msg);
            if (msg.message == WM_QUIT) g_running = false;
        }

        if (GetAsyncKeyState(g_cfg.menuKey) & 1)
            g_cfg.menuOpen = !g_cfg.menuOpen;

        // Click-through toggle via dynapi (no GetWindowLong/SetWindowLong literals in IAT).
        LONG ex = dynapi::pGetWindowLongW(g_hwnd, GWL_EXSTYLE);
        if (g_cfg.menuOpen) ex &= ~WS_EX_TRANSPARENT;
        else                ex |=  WS_EX_TRANSPARENT;
        dynapi::pSetWindowLongW(g_hwnd, GWL_EXSTYLE, ex);

        Tick();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        RenderESP();
        RenderAimOverlay();
        RenderMisc();
        RenderMenu();
        ImGui::Render();
        const float clear[4] = { 0, 0, 0, 0 };
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        g_ctx->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(g_hwnd);
    UnregisterClassW(wc.lpszClassName, hInst);
    return 0;
}
