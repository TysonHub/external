#include "Overlay.h"
#include <dwmapi.h>
#include <string>
#include <cmath>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI OverlayWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

void Overlay::ApplyStyle() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(12, 12);
    style.WindowRounding = 4.0f;
    style.FramePadding = ImVec2(8, 5);
    style.FrameRounding = 3.0f;
    style.ItemSpacing = ImVec2(10, 8);
    style.TabRounding = 2.0f;
    style.ScrollbarSize = 12.0f;
    style.GrabMinSize = 10.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.TabBorderSize = 1.0f;

    ImVec4 accent(menuAccentColor[0], menuAccentColor[1], menuAccentColor[2], menuAccentColor[3]);
    ImVec4 accentDark(menuAccentColor[0] * 0.4f, menuAccentColor[1] * 0.4f, menuAccentColor[2] * 0.6f, 1.0f);
    ImVec4 accentMed(menuAccentColor[0] * 0.6f, menuAccentColor[1] * 0.5f, menuAccentColor[2] * 0.8f, 1.0f);

    ImVec4* c = style.Colors;

    c[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.10f, 0.96f);
    c[ImGuiCol_Border] = ImVec4(accent.x * 0.5f, accent.y * 0.4f, accent.z * 0.7f, 0.60f);
    c[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.06f, 0.14f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.08f, 0.20f, 1.00f);

    c[ImGuiCol_Tab] = ImVec4(0.12f, 0.10f, 0.18f, 1.00f);
    c[ImGuiCol_TabHovered] = accentMed;
    c[ImGuiCol_TabActive] = accentDark;
    c[ImGuiCol_TabSelected] = accentDark;
    c[ImGuiCol_TabSelectedOverline] = accent;

    c[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.10f, 0.18f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.15f, 0.30f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.25f, 0.18f, 0.40f, 1.00f);

    c[ImGuiCol_CheckMark] = accent;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = ImVec4(accent.x * 1.2f, accent.y * 1.2f, accent.z * 1.0f, 1.00f);

    c[ImGuiCol_Button] = ImVec4(0.15f, 0.12f, 0.22f, 1.00f);
    c[ImGuiCol_ButtonHovered] = accentMed;
    c[ImGuiCol_ButtonActive] = accentDark;

    c[ImGuiCol_Header] = ImVec4(0.20f, 0.15f, 0.30f, 1.00f);
    c[ImGuiCol_HeaderHovered] = accentMed;
    c[ImGuiCol_HeaderActive] = accentDark;

    c[ImGuiCol_Text] = ImVec4(0.92f, 0.92f, 0.97f, 1.00f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);

    c[ImGuiCol_Separator] = ImVec4(accent.x * 0.5f, accent.y * 0.4f, accent.z * 0.7f, 0.50f);
}

bool Overlay::Init() {
    robloxWindow = FindWindowA(nullptr, "Roblox");
    if (!robloxWindow) return false;

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"OverlayClass";
    RegisterClassEx(&wc);

    overlayWindow = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"",
        WS_POPUP,
        0, 0, screenW, screenH,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    SetLayeredWindowAttributes(overlayWindow, RGB(0, 0, 0), 255, LWA_ALPHA);
    MARGINS margins = { -1 };
    DwmExtendFrameIntoClientArea(overlayWindow, &margins);

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = screenW;
    sd.BufferDesc.Height = screenH;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = overlayWindow;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION,
        &sd, &swapchain, &device, &featureLevel, &context
    );
    if (FAILED(hr)) return false;

    ID3D11Texture2D* backBuffer;
    swapchain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    device->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
    backBuffer->Release();

    ShowWindow(overlayWindow, SW_SHOWDEFAULT);
    UpdateWindow(overlayWindow);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    // Fonts
    normalFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 14.0f);
    boldFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consolab.ttf", 16.0f);
    titleFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consolab.ttf", 18.0f);

    // Fallback if fonts fail
    if (!normalFont) normalFont = io.Fonts->AddFontDefault();
    if (!boldFont) boldFont = normalFont;
    if (!titleFont) titleFont = boldFont;

    ImGui_ImplWin32_Init(overlayWindow);
    ImGui_ImplDX11_Init(device, context);

    ApplyStyle();

    return true;
}

void Overlay::SyncWithRoblox() {
    if (!robloxWindow || !IsWindow(robloxWindow)) return;
    RECT rc;
    GetWindowRect(robloxWindow, &rc);
    MoveWindow(overlayWindow, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, TRUE);
}

void Overlay::SetClickThrough(bool enabled) {
    if (clickThroughEnabled == enabled) return;
    clickThroughEnabled = enabled;

    LONG style = GetWindowLong(overlayWindow, GWL_EXSTYLE);
    if (enabled) {
        style |= WS_EX_TRANSPARENT;
    }
    else {
        style &= ~WS_EX_TRANSPARENT;
    }
    SetWindowLong(overlayWindow, GWL_EXSTYLE, style);
}

void Overlay::BeginFrame() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Overlay::DrawPlayerESP(const PlayerData& player) {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    float boxHeight = std::abs(player.screenFeet.y - player.screenHead.y);
    float boxWidth = boxHeight * 0.45f;

    ImVec2 topLeft(player.screenHead.x - boxWidth / 2, player.screenHead.y);
    ImVec2 bottomRight(player.screenHead.x + boxWidth / 2, player.screenFeet.y);

    ImU32 espCol = ImGui::ColorConvertFloat4ToU32(ImVec4(espColor[0], espColor[1], espColor[2], espColor[3]));

    // ============ 2D BOX ============
    if (showBoxes) {
        // Black outline
        draw->AddRect(
            ImVec2(topLeft.x - 1, topLeft.y - 1),
            ImVec2(bottomRight.x + 1, bottomRight.y + 1),
            IM_COL32(0, 0, 0, 200), 0, 0, 3.0f
        );
        // Colored box
        draw->AddRect(topLeft, bottomRight, espCol, 0, 0, 1.5f);
    }

    // ============ NAME ============
    if (showNames) {
        ImGui::PushFont(normalFont);
        ImVec2 textSize = ImGui::CalcTextSize(player.name.c_str());
        float nameX = player.screenHead.x - textSize.x / 2;
        float nameY = topLeft.y - textSize.y - 4;

        draw->AddText(normalFont, 14.0f, ImVec2(nameX + 1, nameY + 1), IM_COL32(0, 0, 0, 200), player.name.c_str());
        draw->AddText(normalFont, 14.0f, ImVec2(nameX, nameY), IM_COL32(255, 255, 255, 255), player.name.c_str());
        ImGui::PopFont();
    }

    // ============ DISTANCE ============
    if (showDistance) {
        char distText[32];
        snprintf(distText, sizeof(distText), "[%dm]", (int)player.distance);
        ImGui::PushFont(normalFont);
        ImVec2 textSize = ImGui::CalcTextSize(distText);
        float distX = player.screenHead.x - textSize.x / 2;
        float distY = bottomRight.y + 3;

        draw->AddText(normalFont, 14.0f, ImVec2(distX + 1, distY + 1), IM_COL32(0, 0, 0, 200), distText);
        draw->AddText(normalFont, 14.0f, ImVec2(distX, distY), IM_COL32(200, 200, 200, 255), distText);
        ImGui::PopFont();
    }

    // ============ HEALTH BAR ============
    if (showHealth) {
        DrawHealthBar(topLeft, bottomRight, player.health, player.maxHealth);
    }

    // ============ SNAPLINES ============
    if (showSnaplines) {
        DrawSnapline(player);
    }

    // ============ SEER (GOLD TOOL NAME) ============
    if (seerEnabled && !player.toolName.empty()) {
        std::string seerText = "* " + player.toolName + " *";

        ImGui::PushFont(boldFont);
        ImVec2 textSize = ImGui::CalcTextSize(seerText.c_str());
        float seerX = player.screenHead.x - textSize.x / 2;
        float seerY = topLeft.y - textSize.y - 24;

        // Gold glow
        draw->AddText(boldFont, 16.0f,
            ImVec2(seerX + 1, seerY + 1),
            IM_COL32(180, 140, 0, 150),
            seerText.c_str()
        );
        // Main gold text
        draw->AddText(boldFont, 16.0f,
            ImVec2(seerX, seerY),
            IM_COL32(255, 215, 0, 255),
            seerText.c_str()
        );
        ImGui::PopFont();
    }
}

void Overlay::DrawHealthBar(ImVec2 topLeft, ImVec2 bottomRight, float health, float maxHealth) {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    float barWidth = 3.0f;
    float barX = topLeft.x - barWidth - 4;
    float barHeight = bottomRight.y - topLeft.y;
    float healthPercent = health / maxHealth;
    if (healthPercent > 1.0f) healthPercent = 1.0f;
    if (healthPercent < 0.0f) healthPercent = 0.0f;

    float filledHeight = barHeight * healthPercent;

    // Background
    draw->AddRectFilled(
        ImVec2(barX - 1, topLeft.y - 1),
        ImVec2(barX + barWidth + 1, bottomRight.y + 1),
        IM_COL32(0, 0, 0, 180)
    );

    // Color: green -> yellow -> red
    int r = (int)((1.0f - healthPercent) * 255);
    int g = (int)(healthPercent * 255);

    draw->AddRectFilled(
        ImVec2(barX, bottomRight.y - filledHeight),
        ImVec2(barX + barWidth, bottomRight.y),
        IM_COL32(r, g, 0, 255)
    );
}

void Overlay::DrawSnapline(const PlayerData& player) {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    ImVec2 screenSize = ImGui::GetIO().DisplaySize;

    ImVec2 bottom(screenSize.x / 2, screenSize.y);
    ImVec2 target(player.screenFeet.x, player.screenFeet.y);

    draw->AddLine(bottom, target, IM_COL32(255, 255, 255, 100), 1.0f);
}

void Overlay::DrawMenu() {
    ImGui::SetNextWindowSize(ImVec2(720, 480), ImGuiCond_FirstUseEver);

    ImGui::PushFont(titleFont);
    ImGui::Begin("DDT Hub | v1.0.0", &showMenu, ImGuiWindowFlags_NoCollapse);
    ImGui::PopFont();

    ImGui::PushFont(normalFont);

    if (ImGui::BeginTabBar("MainTabs")) {

        // ============ VISUALS TAB ============
        if (ImGui::BeginTabItem("  Visuals  ")) {
            currentTab = 0;
            ImGui::Spacing();

            ImGui::Columns(2, "VisualsColumns", true);

            // Left column - ESP Main
            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "ESP Main");
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::Checkbox("Enable ESP", &espEnabled);
            ImGui::Checkbox("Show Boxes", &showBoxes);
            ImGui::Checkbox("Show Names", &showNames);
            ImGui::Checkbox("Show Health", &showHealth);
            ImGui::Checkbox("Show Snaplines", &showSnaplines);
            ImGui::Checkbox("Show Distance", &showDistance);
            ImGui::Checkbox("Show Dead/Corpse", &showDead);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Seer");
            ImGui::Checkbox("Show Equipped Tool", &seerEnabled);

            // Right column - ESP Settings
            ImGui::NextColumn();

            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "ESP Settings");
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::SliderInt("Max Distance", &maxDistance, 100, 2000);

            ImGui::Spacing();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Players Detected: %d", (int)cachedPlayers.size());

            ImGui::Columns(1);
            ImGui::EndTabItem();
        }

        // ============ GRAPPLE TAB ============
        if (ImGui::BeginTabItem("  Grapple  ")) {
            currentTab = 1;
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "Grapple Features");
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::Text("Coming soon...");
            ImGui::EndTabItem();
        }

        // ============ SETTINGS TAB ============
        if (ImGui::BeginTabItem("  Settings  ")) {
            currentTab = 2;
            ImGui::Spacing();

            ImGui::Columns(2, "SettingsColumns", true);

            // Left column - Safety
            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "Safety Settings");
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::SliderInt("Update Interval", &updateRate, 4, 30);
            ImGui::Text("Updates/sec: ~%.0f", 60.0f / (float)updateRate);
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Higher = Safer");

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "Controls");
            ImGui::Text("INSERT - Toggle Menu");
            ImGui::Text("END    - Exit Program");

            // Right column - Appearance
            ImGui::NextColumn();

            ImGui::TextColored(ImVec4(0.7f, 0.4f, 1.0f, 1.0f), "Appearance");
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::Text("ESP Color");
            ImGui::ColorEdit4("##ESPColor", espColor, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

            ImGui::Spacing();
            ImGui::Text("Menu Accent Color");
            if (ImGui::ColorEdit4("##MenuColor", menuAccentColor, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar)) {
                ApplyStyle(); // Reapply when changed
            }

            ImGui::Spacing();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "DDT Hub v1.0.0");

            ImGui::Columns(1);
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::PopFont();
    ImGui::End();
}

void Overlay::Render(Roblox& rbx) {
    SyncWithRoblox();

    // When menu is open, allow mouse interaction with overlay
    // When menu is closed, make overlay click-through
    SetClickThrough(!showMenu);

    tick++;
    if (tick % updateRate == 0) {
        rbx.UpdateCache();
        cachedPlayers = rbx.GetPlayerList();
        tick = 0;
    }

    if (espEnabled) {
        for (const auto& player : cachedPlayers) {
            if (!player.onScreen) continue;
            if (player.distance > (float)maxDistance) continue;
            if (!showDead && player.health <= 0) continue;
            DrawPlayerESP(player);
        }
    }

    if (showMenu) {
        DrawMenu();
    }
}

void Overlay::EndFrame() {
    ImGui::Render();
    float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    context->OMSetRenderTargets(1, &renderTarget, nullptr);
    context->ClearRenderTargetView(renderTarget, clearColor);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    swapchain->Present(1, 0);
}

bool Overlay::ShouldClose() const {
    return !IsWindow(overlayWindow);
}