#include <windows.h>
#include <iostream>
#include <fstream>  
#include <string>

int main() {
    const char* pipeName = "\\\\.\\pipe\\MyPipe";

    std::ofstream log("server.log", std::ios::app);
    if (!log.is_open()) {
        std::cerr << "Cannot open server.log for writing\n";
        return 1;
    }

    auto logPrint = [&](const std::string& message) {
        std::cout << message << std::endl;  
        log << message << std::endl;        
        };

    logPrint("SERVER: Starting...");

    while (true) {
        logPrint("SERVER: Creating pipe...");

        HANDLE pipe = CreateNamedPipeA(
            pipeName,
            PIPE_ACCESS_INBOUND,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            0, 0, 0, NULL
        );

        if (pipe == INVALID_HANDLE_VALUE) {
            logPrint("SERVER: Cannot create pipe");
            return 1;
        }

        logPrint("SERVER: Waiting for client...");
        BOOL connected = ConnectNamedPipe(pipe, NULL);

        if (!connected) {
            logPrint("SERVER: Error when connecting");
            CloseHandle(pipe);
            continue;
        }

        char buffer[256];
        DWORD bytesRead;

        while (ReadFile(pipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
            buffer[bytesRead] = '\0';
            logPrint("SERVER: received -> " + std::string(buffer));
        }

        logPrint("SERVER: client disconnected");
        CloseHandle(pipe);
    }

    return 0;
}
