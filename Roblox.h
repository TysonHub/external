#pragma once
#include <windows.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include "Vector.h"

// ============ UPDATE THESE OFFSETS REGULARLY ============
// These change with every Roblox update
// Find updated offsets on GitHub or UnknownCheats
namespace Offsets {
    inline uintptr_t DataModel = 0x1A3A5D0;
    inline uintptr_t Name = 0x28;
    inline uintptr_t ClassName = 0x18;
    inline uintptr_t Children = 0x50;
    inline uintptr_t LocalPlayer = 0x138;
    inline uintptr_t Character = 0xA0;
    inline uintptr_t Position = 0xC0;
    inline uintptr_t Health = 0x268;
    inline uintptr_t MaxHealth = 0x26C;
    inline uintptr_t CameraSubject = 0x4C4;
    inline uintptr_t ViewportSize = 0xEC;
}

struct PlayerData {
    std::string name;
    std::string toolName;
    Vector3 position;
    Vector3 headPosition;
    float health = 100.f;
    float maxHealth = 100.f;
    float distance = 0.f;
    bool onScreen = false;
    Vector2 screenPos;
    Vector2 screenHead;
    Vector2 screenFeet;
};

class Roblox {
private:
    HANDLE hProcess = nullptr;
    DWORD processId = 0;
    uintptr_t baseAddress = 0;
    uintptr_t dataModel = 0;

    // Cached data
    Vector3 cameraPosition;
    Vector2 viewportSize;
    uintptr_t localPlayerAddr = 0;

    // Internal helpers
    uintptr_t GetModuleBase(DWORD pid, const wchar_t* moduleName);
    uintptr_t FindInstance(uintptr_t parent, const std::string& name);
    uintptr_t FindInstanceOfClass(uintptr_t parent, const std::string& className);
    std::vector<uintptr_t> GetChildren(uintptr_t instance);
    std::string GetName(uintptr_t instance);
    std::string GetClassName(uintptr_t instance);

public:
    bool Attach();
    void UpdateCache();
    bool WorldToScreen(const Vector3& world, Vector2& screen);
    std::vector<PlayerData> GetPlayerList();
    Vector2 GetViewport() const { return viewportSize; }

    template<class T>
    T Read(uintptr_t addr) {
        T val{};
        ReadProcessMemory(hProcess, (LPCVOID)addr, &val, sizeof(T), nullptr);
        return val;
    }

    std::string ReadString(uintptr_t addr, int maxLen = 64);
};