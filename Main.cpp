#include "Overlay.h"
#include "OffsetUpdater.h"
#include <iostream>
#include <sstream>

int main() {
    std::cout << "========================================\n";
    std::cout << "   External ESP - Educational Only\n";
    std::cout << "========================================\n\n";

    // Try to auto-update offsets
    std::cout << "[*] Checking for offset updates...\n";
    if (OffsetUpdater::UpdateOffsets()) {
        std::cout << "[+] Offsets updated successfully!\n";
    }
    else {
        std::cout << "[!] Could not fetch offsets. Using defaults.\n";
    }

    Roblox rbx;
    if (!rbx.Attach()) {
        std::cout << "[-] Roblox not found! Make sure Roblox is running.\n";
        system("pause");
        return 1;
    }
    std::cout << "[+] Attached to Roblox!\n";

    Overlay overlay;
    if (!overlay.Init()) {
        std::cout << "[-] Failed to create overlay.\n";
        system("pause");
        return 1;
    }
    std::cout << "[+] Overlay created!\n";
    std::cout << "[+] Press INSERT to toggle menu.\n";
    std::cout << "[+] Press END to exit.\n\n";

    while (!overlay.ShouldClose()) {
        overlay.BeginFrame();
        overlay.Render(rbx);
        overlay.EndFrame();

        if (GetAsyncKeyState(VK_INSERT) & 1)
            overlay.ToggleMenu();

        if (GetAsyncKeyState(VK_END) & 1)
            break;

        Sleep(8);
    }

    return 0;
}