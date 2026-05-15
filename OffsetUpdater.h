#pragma once
#include <string>
#include <sstream>
#include <windows.h>
#include <wininet.h>
#include "Roblox.h"
#pragma comment(lib, "wininet.lib")

namespace OffsetUpdater {

    // Change this URL to wherever your offsets are hosted
    // Could be a GitHub raw file, Pastebin, your own server, etc.
    // Format expected: key=value per line
    // Example:
    //   DataModel=0x1A3A5D0
    //   Name=0x28
    //   Children=0x50
    //   etc.
    const std::string OFFSET_URL = "https://pastebin.com/raw/Y1TnAKy3";

    inline std::string DownloadString(const std::string& url) {
        std::string result = "";
        HINTERNET hInternet = InternetOpenA("OffsetUpdater", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
        if (!hInternet) return result;

        HINTERNET hUrl = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
        if (!hUrl) {
            InternetCloseHandle(hInternet);
            return result;
        }

        char buffer[4096];
        DWORD bytesRead = 0;
        while (InternetReadFile(hUrl, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) {
            buffer[bytesRead] = '\0';
            result += buffer;
        }

        InternetCloseHandle(hUrl);
        InternetCloseHandle(hInternet);
        return result;
    }

    inline uintptr_t ParseHex(const std::string& str) {
        return (uintptr_t)strtoull(str.c_str(), nullptr, 16);
    }

    inline bool UpdateOffsets() {
        std::string data = DownloadString(OFFSET_URL);
        if (data.empty()) return false;

        // Parse line by line: key=0xVALUE
        std::istringstream stream(data);
        std::string line;

        while (std::getline(stream, line)) {
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;

            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);

            // Remove whitespace
            while (!key.empty() && key.back() == ' ') key.pop_back();
            while (!val.empty() && val.front() == ' ') val.erase(val.begin());

            uintptr_t offset = ParseHex(val);

            if (key == "DataModel")     Offsets::DataModel = offset;
            if (key == "Name")          Offsets::Name = offset;
            if (key == "ClassName")     Offsets::ClassName = offset;
            if (key == "Children")      Offsets::Children = offset;
            if (key == "LocalPlayer")   Offsets::LocalPlayer = offset;
            if (key == "Character")     Offsets::Character = offset;
            if (key == "Position")      Offsets::Position = offset;
            if (key == "Health")        Offsets::Health = offset;
            if (key == "MaxHealth")     Offsets::MaxHealth = offset;
            if (key == "CameraSubject") Offsets::CameraSubject = offset;
            if (key == "ViewportSize")  Offsets::ViewportSize = offset;
        }

        return true;
    }
}