#include <windows.h>
#include <iostream>
#include <string>
#include <thread>
#include <fstream>  

int main(int argc, char* argv[]) {

    if (argc < 2) {
        std::cout << "Usage: client.exe <id>\n";
        return 1;
    }

    std::string id = argv[1];
    const char* pipeName = "\\\\.\\pipe\\MyPipe";

    std::ofstream log("client.log", std::ios::app);
    if (!log.is_open()) {
        std::cerr << "Cannot open client.log for writing\n";
        return 1;
    }

    auto logPrint = [&](const std::string& message) {
        std::cout << message << std::endl; 
        log << message << std::endl;    
        };

    logPrint("CLIENT " + id + ": starting...");

    while (true) {
        HANDLE pipe = CreateFileA(
            pipeName,
            GENERIC_WRITE,
            0,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );

        if (pipe == INVALID_HANDLE_VALUE) {
            logPrint("CLIENT " + id + ": server not ready, retrying...");
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }

        std::string msg = "Message from client " + id;

        DWORD written;
        WriteFile(pipe, msg.c_str(), (DWORD)msg.size(), &written, NULL);

        logPrint("CLIENT " + id + ": sent -> " + msg);

        CloseHandle(pipe);

        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    return 0;
}
