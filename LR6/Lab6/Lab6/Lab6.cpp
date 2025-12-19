#include <windows.h>
#include <iostream>
#include <string>

std::string readRegistryString(HKEY root, const char* path, const char* value) {
    HKEY hKey;
    char buffer[256];
    DWORD bufferSize = sizeof(buffer);

    if (RegOpenKeyExA(root, path, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return "Unknown";

    if (RegQueryValueExA(hKey, value, nullptr, nullptr,
        reinterpret_cast<LPBYTE>(buffer), &bufferSize) != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return "Unknown";
    }

    RegCloseKey(hKey);
    return std::string(buffer);
}

void printOSInfo() {
#ifdef _WIN64
    std::cout << "OS: Windows (x64)\n";
#else
    std::cout << "OS: Windows (x86)\n";
#endif
}

void printCPUInfo() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);

    std::cout << "CPU architecture: ";
    switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64:
        std::cout << "x64";
        break;
    case PROCESSOR_ARCHITECTURE_INTEL:
        std::cout << "x86";
        break;
    default:
        std::cout << "Unknown";
    }

    std::cout << "\nCPU cores: " << sysInfo.dwNumberOfProcessors << "\n";
}

void printMemoryInfo() {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(memInfo);
    GlobalMemoryStatusEx(&memInfo);

    std::cout << "RAM total: "
        << memInfo.ullTotalPhys / (1024 * 1024) << " MB\n";
    std::cout << "RAM available: "
        << memInfo.ullAvailPhys / (1024 * 1024) << " MB\n";
}

void printDiskInfo() {
    ULARGE_INTEGER freeBytes, totalBytes;
    GetDiskFreeSpaceExA("C:\\", &freeBytes, &totalBytes, nullptr);

    std::cout << "Disk C:\\ total: "
        << totalBytes.QuadPart / (1024 * 1024 * 1024) << " GB\n";
    std::cout << "Disk C:\\ free: "
        << freeBytes.QuadPart / (1024 * 1024 * 1024) << " GB\n";
}

void printUserInfo() {
    char computerName[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = sizeof(computerName);
    GetComputerNameA(computerName, &size);

    char userName[256];
    size = sizeof(userName);
    GetUserNameA(userName, &size);

    std::cout << "Computer name: " << computerName << "\n";
    std::cout << "User name: " << userName << "\n";
}

void printUptime() {
    std::cout << "System uptime: "
        << GetTickCount64() / 1000 << " seconds\n";
}

void printWindowsVersionFromRegistry() {
    std::cout << "\nWindows version (from registry):\n";

    std::string productName = readRegistryString(
        HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        "ProductName"
    );

    std::string build = readRegistryString(
        HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        "CurrentBuild"
    );

    std::string displayVersion = readRegistryString(
        HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        "DisplayVersion"
    );

    std::cout << "Product name: " << productName << "\n";
    std::cout << "Build: " << build << "\n";
    std::cout << "Version: " << displayVersion << "\n";
}

int main() {
    std::cout << "===== SYSTEM INFORMATION =====\n\n";

    printOSInfo();
    printCPUInfo();
    std::cout << "\n";

    printMemoryInfo();
    std::cout << "\n";

    printDiskInfo();
    std::cout << "\n";

    printUserInfo();
    std::cout << "\n";

    printUptime();
    printWindowsVersionFromRegistry();

    return 0;
}
