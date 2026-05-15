#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include "Roblox.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

class Overlay {
private:
    HWND overlayWindow = nullptr;
    HWND robloxWindow = nullptr;

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapchain = nullptr;
    ID3D11RenderTargetView* renderTarget = nullptr;

    // Menu state
    bool showMenu = true;
    int currentTab = 1; // 0=Aim, 1=Visuals, 2=Misc, 3=Settings

    // ESP settings
    bool clickThroughEnabled = false;
    bool espEnabled = true;
    bool showBoxes = true;
    bool showNames = true;
    bool showHealth = true;
    bool showSnaplines = false;
    bool showDistance = true;
    bool showDead = false;
    bool seerEnabled = true;
    int maxDistance = 1000;
    float menuAccentColor[4] = { 0.7f, 0.4f, 1.0f, 1.0f }; // Purple default
    float espColor[4] = { 0.7f, 0.4f, 1.0f, 1.0f }; // Purple default

    // Safety
    int updateRate = 12;
    int tick = 0;
    std::vector<PlayerData> cachedPlayers;

    ImFont* normalFont = nullptr;
    ImFont* boldFont = nullptr;
    ImFont* titleFont = nullptr;

    void SetClickThrough(bool enabled);
    void DrawPlayerESP(const PlayerData& player);
    void DrawHealthBar(ImVec2 topLeft, ImVec2 bottomRight, float health, float maxHealth);
    void DrawSnapline(const PlayerData& player);
    void DrawMenu();
    void SyncWithRoblox();
    void ApplyStyle();

public:
    bool Init();
    void BeginFrame();
    void Render(Roblox& rbx);
    void EndFrame();
    void ToggleMenu() { showMenu = !showMenu; }
    bool ShouldClose() const;
};