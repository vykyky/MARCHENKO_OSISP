#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <atomic>
#include <fstream>

class FileIOTester {
private:
    std::string filename_;
    DWORD fileSize_;
    HANDLE fileHandle_;

public:
    FileIOTester(const std::string& filename, DWORD fileSize = 1024 * 1024) 
        : filename_(filename), fileSize_(fileSize), fileHandle_(INVALID_HANDLE_VALUE) {}

    ~FileIOTester() {
        if (fileHandle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(fileHandle_);
        }
    }

    // Синхронный ввод-вывод
    double synchronousWrite(const std::vector<char>& data) {
        auto start = std::chrono::high_resolution_clock::now();
        
        fileHandle_ = CreateFileA(
            filename_.c_str(),
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (fileHandle_ == INVALID_HANDLE_VALUE) {
            std::cerr << "Ошибка создания файла: " << GetLastError() << std::endl;
            return -1;
        }

        DWORD bytesWritten;
        BOOL result = WriteFile(
            fileHandle_,
            data.data(),
            static_cast<DWORD>(data.size()),
            &bytesWritten,
            NULL
        );

        CloseHandle(fileHandle_);
        fileHandle_ = INVALID_HANDLE_VALUE;

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        if (!result) {
            std::cerr << "Ошибка записи: " << GetLastError() << std::endl;
            return -1;
        }

        return duration.count();
    }

    // Асинхронный ввод-вывод
    double asynchronousWrite(const std::vector<char>& data) {
        auto start = std::chrono::high_resolution_clock::now();
        
        fileHandle_ = CreateFileA(
            filename_.c_str(),
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_FLAG_OVERLAPPED,
            NULL
        );

        if (fileHandle_ == INVALID_HANDLE_VALUE) {
            std::cerr << "Ошибка создания файла: " << GetLastError() << std::endl;
            return -1;
        }

        OVERLAPPED overlapped = {};
        overlapped.Offset = 0;
        overlapped.OffsetHigh = 0;
        
        overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

        DWORD bytesWritten;
        BOOL result = WriteFile(
            fileHandle_,
            data.data(),
            static_cast<DWORD>(data.size()),
            &bytesWritten,
            &overlapped
        );

        if (!result && GetLastError() != ERROR_IO_PENDING) {
            std::cerr << "Ошибка асинхронной записи: " << GetLastError() << std::endl;
            CloseHandle(overlapped.hEvent);
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
            return -1;
        }

        DWORD waitResult = WaitForSingleObject(overlapped.hEvent, INFINITE);
        
        if (waitResult == WAIT_OBJECT_0) {
           
            if (!GetOverlappedResult(fileHandle_, &overlapped, &bytesWritten, FALSE)) {
                std::cerr << "Ошибка GetOverlappedResult: " << GetLastError() << std::endl;
            }
        }

        CloseHandle(overlapped.hEvent);
        CloseHandle(fileHandle_);
        fileHandle_ = INVALID_HANDLE_VALUE;

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        return duration.count();
    }

    // Отображение файла в память
    double memoryMappedWrite(const std::vector<char>& data) {
        auto start = std::chrono::high_resolution_clock::now();
        
        fileHandle_ = CreateFileA(
            filename_.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (fileHandle_ == INVALID_HANDLE_VALUE) {
            std::cerr << "Ошибка создания файла: " << GetLastError() << std::endl;
            return -1;
        }

        SetFilePointer(fileHandle_, data.size(), NULL, FILE_BEGIN);
        SetEndOfFile(fileHandle_);

        HANDLE fileMapping = CreateFileMapping(
            fileHandle_,
            NULL,
            PAGE_READWRITE,
            0,
            data.size(),
            NULL
        );

        if (fileMapping == NULL) {
            std::cerr << "Ошибка создания файлового отображения: " << GetLastError() << std::endl;
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
            return -1;
        }

        LPVOID mappedData = MapViewOfFile(
            fileMapping,
            FILE_MAP_WRITE,
            0,
            0,
            data.size()
        );

        if (mappedData == NULL) {
            std::cerr << "Ошибка отображения файла: " << GetLastError() << std::endl;
            CloseHandle(fileMapping);
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
            return -1;
        }

        memcpy(mappedData, data.data(), data.size());

        UnmapViewOfFile(mappedData);
        CloseHandle(fileMapping);
        CloseHandle(fileHandle_);
        fileHandle_ = INVALID_HANDLE_VALUE;

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        return duration.count();
    }

    // Многопоточный ввод-вывод
    double multiThreadedWrite(const std::vector<char>& data, int numThreads = 4) {
        auto start = std::chrono::high_resolution_clock::now();

        fileHandle_ = CreateFileA(
            filename_.c_str(),
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_ALWAYS,
            FILE_FLAG_OVERLAPPED,
            NULL
        );

        if (fileHandle_ == INVALID_HANDLE_VALUE) {
            std::cerr << "Ошибка создания файла: " << GetLastError() << std::endl;
            return -1;
        }

        size_t chunkSize = data.size() / numThreads;
        std::vector<std::thread> threads;

        for (int i = 0; i < numThreads; ++i) {
            threads.emplace_back([&, i]() {
                size_t startPos = i * chunkSize;
                size_t endPos = (i == numThreads - 1) ? data.size() : startPos + chunkSize;

                OVERLAPPED overlapped = {};
                overlapped.Offset = static_cast<DWORD>(startPos);
                overlapped.OffsetHigh = static_cast<DWORD>((startPos >> 32) & 0xFFFFFFFF);
                overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

                DWORD bytesWritten;
                BOOL result = WriteFile(
                    fileHandle_,
                    data.data() + startPos,
                    static_cast<DWORD>(endPos - startPos),
                    &bytesWritten,
                    &overlapped
                );

                if (!result && GetLastError() != ERROR_IO_PENDING) {
                    std::cerr << "Ошибка записи: " << GetLastError() << std::endl;
                }

                WaitForSingleObject(overlapped.hEvent, INFINITE);
                CloseHandle(overlapped.hEvent);
                });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        CloseHandle(fileHandle_);
        fileHandle_ = INVALID_HANDLE_VALUE;

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        return duration.count();
    }
};

std::vector<char> generateTestData(size_t size) {
    std::vector<char> data(size);
    for (size_t i = 0; i < size; ++i) {
        data[i] = static_cast<char>(i % 256);
    }
    return data;
}

int main() {
    SetConsoleOutputCP(1251); 
    
    const size_t DATA_SIZE = 100 * 1024 * 1024; 
    const int NUM_TESTS = 5;
    
    std::cout << "------------- Сравнение методов ввода-вывода -------------" << std::endl;
    std::cout << "Размер тестовых данных: " << DATA_SIZE / (1024 * 1024) << " MB" << std::endl;
    std::cout << "Количество тестов: " << NUM_TESTS << std::endl << std::endl;

    FileIOTester tester("test_file.bin");
    auto testData = generateTestData(DATA_SIZE);

    double syncTimes = 0, asyncTimes = 0, mmapTimes = 0, threadTimes = 0;

    for (int i = 0; i < NUM_TESTS; ++i) {
        std::cout << "Тест " << (i + 1) << " из " << NUM_TESTS << "..." << std::endl;
        
        double syncTime = tester.synchronousWrite(testData);
        double asyncTime = tester.asynchronousWrite(testData);
        double mmapTime = tester.memoryMappedWrite(testData);
        double threadTime = tester.multiThreadedWrite(testData);

        syncTimes += syncTime;
        asyncTimes += asyncTime;
        mmapTimes += mmapTime;
        threadTimes += threadTime;

        std::cout << "  Синхронный: " << syncTime * 1000 << " мс" << std::endl;
        std::cout << "  Асинхронный: " << asyncTime * 1000 << " мс" << std::endl;
        std::cout << "  Memory Mapped: " << mmapTime * 1000 << " мс" << std::endl;
        std::cout << "  Многопоточный: " << threadTime * 1000 << " мс" << std::endl;
        std::cout << std::endl;
    }

    std::cout << "-------------РЕЗУЛЬТАТЫ -------------" << std::endl;
    std::cout << "Среднее время выполнения:" << std::endl;
    std::cout << "Синхронный ввод-вывод: " << (syncTimes / NUM_TESTS) * 1000 << " мс" << std::endl;
    std::cout << "Асинхронный ввод-вывод: " << (asyncTimes / NUM_TESTS) * 1000 << " мс" << std::endl;
    std::cout << "Отображение в память: " << (mmapTimes / NUM_TESTS) * 1000 << " мс" << std::endl;
    std::cout << "Многопоточный: " << (threadTimes / NUM_TESTS) * 1000 << " мс" << std::endl;

    std::cout << std::endl << "------------- СРАВНЕНИЕ ПРОИЗВОДИТЕЛЬНОСТИ -------------" << std::endl;
    double baseTime = syncTimes / NUM_TESTS;
    std::cout << "Относительная производительность (синхронный = 1.0):" << std::endl;
    std::cout << "Асинхронный: " << (baseTime / (asyncTimes / NUM_TESTS)) << "x" << std::endl;
    std::cout << "Memory Mapped: " << (baseTime / (mmapTimes / NUM_TESTS)) << "x" << std::endl;
    std::cout << "Многопоточный: " << (baseTime / (threadTimes / NUM_TESTS)) << "x" << std::endl;

    return 0;
}