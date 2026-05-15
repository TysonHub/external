#include "Roblox.h"
#include <iostream>

uintptr_t Roblox::GetModuleBase(DWORD pid, const wchar_t* moduleName) {
    uintptr_t modBase = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);
        if (Module32First(hSnap, &modEntry)) {
            do {
                if (!_wcsicmp(modEntry.szModule, moduleName)) {
                    modBase = (uintptr_t)modEntry.modBaseAddr;
                    break;
                }
            } while (Module32Next(hSnap, &modEntry));
        }
    }
    CloseHandle(hSnap);
    return modBase;
}

bool Roblox::Attach() {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);

    bool found = false;
    if (Process32First(hSnap, &pe)) {
        do {
            if (!_wcsicmp(pe.szExeFile, L"RobloxPlayerBeta.exe")) {
                processId = pe.th32ProcessID;
                found = true;
                break;
            }
        } while (Process32Next(hSnap, &pe));
    }
    CloseHandle(hSnap);
    if (!found) return false;

    hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, processId);
    if (!hProcess) return false;

    baseAddress = GetModuleBase(processId, L"RobloxPlayerBeta.exe");
    if (!baseAddress) return false;

    std::cout << "[+] Base: 0x" << std::hex << baseAddress << std::dec << "\n";
    return true;
}

std::string Roblox::ReadString(uintptr_t addr, int maxLen) {
    if (!addr) return "";
    char buf[128] = {0};
    if (maxLen > 127) maxLen = 127;
    ReadProcessMemory(hProcess, (LPCVOID)addr, buf, maxLen, nullptr);
    buf[maxLen] = '\0';
    return std::string(buf);
}

std::string Roblox::GetName(uintptr_t instance) {
    if (!instance) return "";
    uintptr_t namePtr = Read<uintptr_t>(instance + Offsets::Name);
    return ReadString(namePtr);
}

std::string Roblox::GetClassName(uintptr_t instance) {
    if (!instance) return "";
    uintptr_t classDesc = Read<uintptr_t>(instance + Offsets::ClassName);
    uintptr_t namePtr = Read<uintptr_t>(classDesc + 0x8);
    return ReadString(namePtr);
}

std::vector<uintptr_t> Roblox::GetChildren(uintptr_t instance) {
    std::vector<uintptr_t> result;
    if (!instance) return result;

    uintptr_t container = Read<uintptr_t>(instance + Offsets::Children);
    if (!container) return result;

    uintptr_t start = Read<uintptr_t>(container + 0x0);
    uintptr_t end   = Read<uintptr_t>(container + 0x8);

    if (end <= start) return result;
    if ((end - start) / 8 > 5000) return result; // Sanity check

    for (uintptr_t p = start; p < end; p += 8) {
        uintptr_t child = Read<uintptr_t>(p);
        if (child) result.push_back(child);
    }
    return result;
}

uintptr_t Roblox::FindInstance(uintptr_t parent, const std::string& name) {
    for (auto child : GetChildren(parent)) {
        if (GetName(child) == name) return child;
    }
    // Recursive search
    for (auto child : GetChildren(parent)) {
        uintptr_t found = FindInstance(child, name);
        if (found) return found;
    }
    return 0;
}

uintptr_t Roblox::FindInstanceOfClass(uintptr_t parent, const std::string& className) {
    for (auto child : GetChildren(parent)) {
        if (GetClassName(child) == className) return child;
    }
    return 0;
}

void Roblox::UpdateCache() {
    dataModel = Read<uintptr_t>(baseAddress + Offsets::DataModel);
    if (!dataModel) return;

    // Get Players service
    uintptr_t players = FindInstance(dataModel, "Players");
    if (players) {
        localPlayerAddr = Read<uintptr_t>(players + Offsets::LocalPlayer);
    }

    // Get camera position
    uintptr_t workspace = FindInstance(dataModel, "Workspace");
    if (workspace) {
        uintptr_t camera = FindInstanceOfClass(workspace, "Camera");
        if (camera) {
            cameraPosition = Read<Vector3>(camera + Offsets::Position);
            viewportSize = Read<Vector2>(camera + Offsets::ViewportSize);
        }
    }
}

bool Roblox::WorldToScreen(const Vector3& world, Vector2& screen) {
    if (viewportSize.x == 0 || viewportSize.y == 0) return false;

    Vector3 rel = world - cameraPosition;
    float dist = std::sqrt(rel.x*rel.x + rel.y*rel.y + rel.z*rel.z);
    if (dist < 0.001f) return false;

    // Simplified projection
    // This is approximate — works for most cases
    float fov = 70.0f;
    float halfFovRad = (fov * 0.5f) * 3.14159f / 180.0f;
    float tanHalf = std::tan(halfFovRad);

    if (rel.z == 0) return false;

    float screenX = (rel.x / (rel.z * tanHalf)) * (viewportSize.x * 0.5f);
    float screenY = (rel.y / (rel.z * tanHalf)) * (viewportSize.y * 0.5f);

    screen.x = (viewportSize.x * 0.5f) + screenX;
    screen.y = (viewportSize.y * 0.5f) - screenY;

    return rel.z > 0.0f;
}

std::vector<PlayerData> Roblox::GetPlayerList() {
    std::vector<PlayerData> list;
    if (!dataModel) {
        OutputDebugStringA("[DEBUG] DataModel is NULL\n");
        return list;
    }

    uintptr_t players = FindInstance(dataModel, "Players");
    if (!players) {
        OutputDebugStringA("[DEBUG] Players service not found\n");
        return list;
    }

    auto playerList = GetChildren(players);
    char debugMsg[128];
    sprintf_s(debugMsg, "[DEBUG] Found %d player entries\n", (int)playerList.size());
    OutputDebugStringA(debugMsg);

    for (auto plrAddr : playerList) {
        // ... rest of the function stays exactly the same
        if (plrAddr == localPlayerAddr) continue;
        if (GetClassName(plrAddr) != "Player") continue;

        uintptr_t character = Read<uintptr_t>(plrAddr + Offsets::Character);
        if (!character) continue;

        // Find HumanoidRootPart
        uintptr_t rootPart = 0;
        uintptr_t head = 0;
        uintptr_t humanoid = 0;
        std::string toolName = "";

        for (auto child : GetChildren(character)) {
            std::string name = GetName(child);
            std::string cls  = GetClassName(child);

            if (name == "HumanoidRootPart") rootPart = child;
            if (name == "Head")             head = child;
            if (cls  == "Humanoid")         humanoid = child;
            if (cls  == "Tool")             toolName = name;
        }

        if (!rootPart) continue;

        PlayerData data;
        data.name = GetName(plrAddr);
        data.position = Read<Vector3>(rootPart + Offsets::Position);
        data.distance = data.position.Distance(cameraPosition);
        data.toolName = toolName;

        // Head position (for seer text placement)
        if (head) {
            data.headPosition = Read<Vector3>(head + Offsets::Position);
            data.headPosition.y += 2.5f; // Slightly above head
        } else {
            data.headPosition = data.position;
            data.headPosition.y += 4.0f;
        }

        // Health
        if (humanoid) {
            data.health = Read<float>(humanoid + Offsets::Health);
            data.maxHealth = Read<float>(humanoid + Offsets::MaxHealth);
            if (data.maxHealth <= 0) data.maxHealth = 100.f;
        }

        // WorldToScreen for body (feet + head for box sizing)
        Vector3 feetPos = data.position;
        feetPos.y -= 3.0f;
        Vector3 topPos = data.position;
        topPos.y += 3.5f;

        Vector2 screenCenter, screenHead, screenFeet, screenSeer;
        bool centerVis = WorldToScreen(data.position, screenCenter);
        bool headVis   = WorldToScreen(topPos, screenHead);
        bool feetVis   = WorldToScreen(feetPos, screenFeet);

        if (centerVis && headVis && feetVis) {
            data.onScreen = true;
            data.screenPos = screenCenter;
            data.screenHead = screenHead;
            data.screenFeet = screenFeet;
            list.push_back(data);
        }
    }
    return list;
}