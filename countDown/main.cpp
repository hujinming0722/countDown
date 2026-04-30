// Dear ImGui: standalone example application for Windows API + DirectX 9

// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).
// - Introduction, links and more at the top of imgui.cpp
//这个主要突破了透明问题
#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
#pragma comment(lib, "d3d9.lib") 
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include <d3d9.h>
#include <tchar.h>
#include<stdint.h>
#include"func.h"
#include<iostream>
// Data
static LPDIRECT3D9              g_pD3D = nullptr;
static LPDIRECT3DDEVICE9        g_pd3dDevice = nullptr;
static bool                     g_DeviceLost = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static D3DPRESENT_PARAMETERS    g_d3dpp = {};

// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void ResetDevice();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

const char* typeOf[] = { (const char*)u8"文字居左",(const char*)u8"文字居右",(const char*)u8"文字居中" };
int typeOfBeforeTextCorretAtSetting = GettypeOfBeforeTextCorret();
int typeOfTimeTextCorretAtSetting = GettypeOfTimeTextCorret();

// Main code
int main(int, char**)
{
    // Make process DPI aware and obtain main monitor scale
    ImGui_ImplWin32_EnableDpiAwareness();
    float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));

    // Create application window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ImGui Example", nullptr };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(
        wc.lpszClassName,
        L"Countdown",
        WS_POPUP | WS_VISIBLE,
        100, 100,
        (int)(800 * main_scale),
        (int)(300 * main_scale),
        nullptr, nullptr, wc.hInstance, nullptr
    );
    ImGui_ImplWin32_EnableAlphaCompositing(hwnd);//这段千万别删，关乎窗口透明,还有imgui_impl_win32.cpp也改过以实现窗口透明，所以尽量别替换，具体是1194-1217

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;       // Enable Multi-Viewport / Platform Windows

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);
    style.FontScaleDpi = main_scale;
    io.ConfigDpiScaleFonts = true;
    io.ConfigDpiScaleViewports = true;

    // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);

    // Load Fonts
    ImFontConfig config;
    config.OversampleH = 1;
    config.OversampleV = 1;
    config.PixelSnapH = true;
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 20.0f, nullptr, io.Fonts->GetGlyphRangesChineseFull());
    io.Fonts->Build();

    // 【修复：全局延迟标志】
    static bool openSettings = false;
    static bool quitApp = false;

    bool exitit = false;
    ImVec4 clear_color = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    bool done = false;
    bool showSettings = false;
    static bool autoStart = IsAutoStartEnabled();
    // Main loop
    while (!done)
    {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (g_DeviceLost)
        {
            HRESULT hr = g_pd3dDevice->TestCooperativeLevel();
            if (hr == D3DERR_DEVICELOST)
            {
                ::Sleep(10);
                continue;
            }
            if (hr == D3DERR_DEVICENOTRESET)
                ResetDevice();
            g_DeviceLost = false;
        }

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            g_d3dpp.BackBufferWidth = g_ResizeWidth;
            g_d3dpp.BackBufferHeight = g_ResizeHeight;
            g_ResizeWidth = g_ResizeHeight = 0;
            ResetDevice();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (openSettings) {
            showSettings = true;
            openSettings = false;
        }
        if (quitApp) {
            done = true;
            quitApp = false;
        }

        {
            ImGui::SetNextWindowSize(ImVec2(0, 0));
            ImGui::Begin("CountDown", &done,
                ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoTitleBar |
                ImGuiWindowFlags_NoResize);

            int64_t left = GetCountdownSeconds();
            int days, hours, mins, secs;
            SplitTime(left, days, hours, mins, secs);
            

            char beforeText[256];
            GetTextBeforeCountDown(beforeText, 256);
            //ImGui::Text((const char*)u8"%s", beforeText);
            // 居左
            int typeOfBeforeTextCorret = GettypeOfBeforeTextCorret();
            if (typeOfBeforeTextCorret==0)
            {
                DrawRichText(beforeText, 0);
            }
            // 居中
            else if (typeOfBeforeTextCorret==2)
            {
                ImVec2 winSize = ImGui::GetWindowSize();
                float windowWidth = winSize.x;
                float textWidth = GetRichTextWidth(beforeText);
                float centerX = (windowWidth - textWidth) * 0.5f;

                DrawRichText(beforeText, centerX);
                //std::cout << centerX << std::endl;
            }
            // 居右
            else if (typeOfBeforeTextCorret==1)
            {
                // 获得可用区域（不会让窗口变长）
                float availW = ImGui::GetContentRegionAvail().x;
                float textW = GetRichTextWidth(beforeText);

                // 真正的居右位置
                float rightX = availW - textW;

                // 防止负数（关键！）
                if (rightX < 0) rightX = 0;

                DrawRichText(beforeText, rightX);
            }


            
            char format[256];
            GetDisplayFormat(format, 256);

            // 直接绘制富文本时间！支持 <c=red> <size=2> 等格式
            

            // 倒计时居左
            int typeOfTimeTextCorret = GettypeOfTimeTextCorret();
            if (typeOfTimeTextCorret == 0)
            {
                DrawRichTextTime(format, days, hours, mins, secs, 0);
            }
            // 倒计时居中
            else if (typeOfTimeTextCorret == 2)
            {
                ImVec2 winSize = ImGui::GetWindowSize();
                float windowWidth = winSize.x;
                float textWidth = GetRichTextWidth(format);
                float centerX = (windowWidth - textWidth) * 0.5f;
                DrawRichTextTime(format, days, hours, mins, secs, centerX);
                //std::cout << centerX << std::endl;
            }
            // 倒计时居右
            else if (typeOfTimeTextCorret == 1)
            {
                // 获得可用区域（不会让窗口变长）
                float availW = ImGui::GetContentRegionAvail().x;
                float textW = GetRichTextWidth(format);

                // 真正的居右位置
                float rightX = availW - textW;

                // 防止负数（关键！）
                if (rightX < 0) rightX = 0;
                DrawRichTextTime(format, days, hours, mins, secs, rightX);
            
            }

            // ============ 右键菜单
            if (ImGui::IsMouseClicked(1) && !showSettings)
            {
                ImGui::OpenPopup("右键菜单");
            }

            if (ImGui::BeginPopup("右键菜单"))
            {
                if (ImGui::MenuItem((const char*)u8"设置"))
                {
                    showSettings = true;
                }
                if (ImGui::MenuItem((const char*)u8"退出"))
                {
                    done = true;
                }
                ImGui::EndPopup();
            }

            if (showSettings)
            {
                static int y, mo, d, h, mi, s;
                static char fmt[256];
                static char charBeforeCountDown[256];
                static bool firstLoad = true;
                


                if (firstLoad) {
                    LoadTargetTime(y, mo, d, h, mi, s);
                    GetDisplayFormat(fmt, sizeof(fmt));
                    GetTextBeforeCountDown(charBeforeCountDown, sizeof(charBeforeCountDown));
                    

                    firstLoad = false;
                }

                if (ImGui::Begin((const char*)u8"倒计时设置", &showSettings, ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::Text((const char*)u8"目标时间设置");
                        ImGui::InputInt((const char*)u8"年", &y);
                        ImGui::InputInt((const char*)u8"月", &mo);
                        ImGui::InputInt((const char*)u8"日", &d);
                        ImGui::InputInt((const char*)u8"时", &h);
                        ImGui::InputInt((const char*)u8"分", &mi);
                        ImGui::InputInt((const char*)u8"秒", &s);
                        ImGui::InputText((const char*)u8"显示格式", fmt, sizeof(fmt));
                        ImGui::Combo((const char*)u8"时间显示格式", &typeOfTimeTextCorretAtSetting, typeOf, 3);
                    ImGui::Text((const char*)u8"倒计时标题设置");
                    
                        ImGui::Combo((const char*)u8"标题显示格式",&typeOfBeforeTextCorretAtSetting,typeOf,3);
                        ImGui::InputText((const char*)u8"倒计时标题", charBeforeCountDown, sizeof(charBeforeCountDown));
                        if (ImGui::Checkbox((const char*)u8"开机自动启动", &autoStart))
                        {
                            SetAutoStart(autoStart); // 勾选/取消勾选 立刻写入注册表生效
                        }
                    if (ImGui::Button((const char*)u8"保存并应用"))
                    {
                        char iniPath[MAX_PATH];
                        GetIniPath(iniPath, MAX_PATH);
                        char buf[32];
                        sprintf_s(buf, _countof(buf), "%d", y);  WritePrivateProfileStringA("TargetTime", "Year", buf, iniPath);
                        sprintf_s(buf, _countof(buf), "%d", mo); WritePrivateProfileStringA("TargetTime", "Month", buf, iniPath);
                        sprintf_s(buf, _countof(buf), "%d", d);  WritePrivateProfileStringA("TargetTime", "Day", buf, iniPath);
                        sprintf_s(buf, _countof(buf), "%d", h);  WritePrivateProfileStringA("TargetTime", "Hour", buf, iniPath);
                        sprintf_s(buf, _countof(buf), "%d", mi); WritePrivateProfileStringA("TargetTime", "Min", buf, iniPath);
                        sprintf_s(buf, _countof(buf), "%d", s);  WritePrivateProfileStringA("TargetTime", "Sec", buf, iniPath);
                        WritePrivateProfileStringA("displayFormat", "TimeFormat", fmt, iniPath);
                        WritePrivateProfileStringA("displayFormat", "textBeforeCountDown", charBeforeCountDown, iniPath);
                        char typeBuf[16];
                        sprintf_s(typeBuf, "%d", typeOfBeforeTextCorretAtSetting); // 数字转字符串
                        WritePrivateProfileStringA("displayFormat", "typeOfBeforeTextCorret", typeBuf, iniPath);
                        char typeBuf2[16];
                        sprintf_s(typeBuf2, "%d", typeOfTimeTextCorretAtSetting); // 数字转字符串
                        WritePrivateProfileStringA("displayFormat", "typeOfTimeTextCorret", typeBuf2, iniPath);
                        showSettings = false;
                        firstLoad = true;
                    }

                    ImGui::SameLine();
                    if (ImGui::Button((const char*)u8"取消"))
                    {
                        showSettings = false;
                        firstLoad = true;
                    }
                }
                ImGui::End();
            }

            ImGui::End();
        }

        if (exitit) return 0;

        // Rendering
        ImGui::EndFrame();
        g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        D3DCOLOR clear_col_dx = D3DCOLOR_RGBA((int)(clear_color.x * clear_color.w * 255.0f), (int)(clear_color.y * clear_color.w * 255.0f), (int)(clear_color.z * clear_color.w * 255.0f), (int)(clear_color.w * 255.0f));
        g_pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear_col_dx, 1.0f, 0);
        if (g_pd3dDevice->BeginScene() >= 0)
        {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }

        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }

        HRESULT result = g_pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
        if (result == D3DERR_DEVICELOST)
            g_DeviceLost = true;
    }

    // Cleanup
    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Helper functions
bool CreateDeviceD3D(HWND hWnd)
{
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
        return false;

    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed = TRUE;
    g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
        return false;

    return true;
}

void CleanupDeviceD3D()
{
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
    if (g_pD3D) { g_pD3D->Release(); g_pD3D = nullptr; }
}

void ResetDevice()
{
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
    if (hr == D3DERR_INVALIDCALL)
        IM_ASSERT(0);
    ImGui_ImplDX9_CreateDeviceObjects();
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}