#include <iostream>
#include <fstream>
#include <sstream>
#include <Windows.h>
#include <filesystem>
#include <chrono>
#include <limits> 


int THREAD_COUNT = 1;
bool show_only_general_info;
std::string filename = "";
int source_length = 0;
int result_length = 0;

struct thread_args {
    int begin;
    int end;
    int index;

    thread_args(int begin, int end, int index) {
        this->begin = begin;
        this->end = end;
        this->index = index;
    }

    thread_args() {
        this->begin = -1;
        this->end = -1;
        this->index = -1;
    }
};

HANDLE* threads;
DWORD* thread_ids;
thread_args* args_arr;

DWORD WINAPI thread_function(LPVOID lpParam) {
    thread_args* args = (thread_args*)lpParam;

    std::fstream file;
    int length = args->end - args->begin + 1;
    char* text = new char[length + 1];
    file.open(filename);
    file.seekg(args->begin);
    file.read(text, length);
    file.close();
    text[length] = 0;

    std::stringstream ss(text);
    auto str = ss.str();
    int total_size = str.size();
    if (args->end == source_length) {
        str[total_size - 1] = 0;
    }

    if (!show_only_general_info) {
        printf("Поток %d - сегмент с %d по %d завершен - размер: %d\n",
            args->index, args->begin, args->end, total_size);
    }

    result_length += total_size;
    delete[] text;
    return 0;
}

void launch_threads() {
    for (int i = 0; i < THREAD_COUNT; i++) {
        threads[i] = CreateThread(NULL, 0, thread_function, &args_arr[i], 0, &thread_ids[i]);
        if (threads[i] == 0) {
            std::cout << "Ошибка создания потока" << i << std::endl;
        }
    }

    WaitForMultipleObjects(THREAD_COUNT, threads, TRUE, INFINITE);

    for (int i = 0; i < THREAD_COUNT; i++) {
        CloseHandle(threads[i]);
    }

    delete[] threads;
    delete[] thread_ids;
    delete[] args_arr;
}

int divide_file_between_threads() {
    std::filesystem::path path = filename;
    int size = 0;
    try {
        size = std::filesystem::file_size(path);
    }
    catch (...) {
        return 1;
    }

    source_length = size;
    int i = 0;
    for (; i < THREAD_COUNT; i++) {
        args_arr[i] = thread_args((size / THREAD_COUNT) * i, (size / THREAD_COUNT) * (i + 1) - 1, i);
    }
    args_arr[i - 1].end = size;
    return 0;
}

int input() {
    std::cout << "Имя файла: \n";
    std::cin >> filename;

    std::cout << "Количество потоков: \n";

    if (!(std::cin >> THREAD_COUNT)) {  
        std::cin.clear(); 
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        std::cout << "Ошибка: введено не число\n";
        return 1;
    }

    if (THREAD_COUNT > 64) {
        THREAD_COUNT = 64;
        std::cout << "Максимальное количество потоков: 64" << std::endl;
    }
    else if (THREAD_COUNT <= 0) {
        std::cout << "Ошибка: значение не может быть меньше 1" << std::endl;
        return 1;
    }

    threads = new HANDLE[THREAD_COUNT];
    thread_ids = new DWORD[THREAD_COUNT];
    args_arr = new thread_args[THREAD_COUNT]{};

    return 0;
}

void testing() {
    for (int i = 1; i <= 64; i++) {
        THREAD_COUNT = i;

        threads = new HANDLE[THREAD_COUNT];
        thread_ids = new DWORD[THREAD_COUNT];
        args_arr = new thread_args[THREAD_COUNT]{};

        filename = "test.txt";
        show_only_general_info = true;

        int file_error = divide_file_between_threads();
        if (file_error) {
            printf("Ошибка при запуске теста #%d\n", i);
            continue;
        }

        auto start = std::chrono::high_resolution_clock::now();
        launch_threads();
        auto end = std::chrono::high_resolution_clock::now();

        printf("Запуск #%d успешно завершен, потоков: %d, время: %I64d микросекунд\n",
            i, i, std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
        printf("\tИсходный файл и результат совпадают: %s\n",
            (source_length == result_length - 1) ? "Да" : "Нет");

        result_length = 0;
    }
}

void process_file() {
    int incorrect_input = input();
    if (incorrect_input) {
        return;
    }

    int file_error = divide_file_between_threads();
    if (file_error) {
        std::cout << "Файл не найден" << std::endl;
        return;
    }

    auto start = std::chrono::high_resolution_clock::now();
    launch_threads();
    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Время выполнения: "
        << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count()
        << " микросекунд" << std::endl;

    std::cout << "Исходный файл и результат совпадают: ";
    std::cout << ((source_length == result_length - 1) ? "Да" : "Нет") << std::endl;

    result_length = 0; // сброс для следующего запуска
}

int main() {
    setlocale(LC_ALL, "Russian");

    while (true) {
        // --- МЕНЮ ---
        int choice;
        std::cout << "\n--- Mеню ---\n";
        std::cout << "1. Обработать файл\n";
        std::cout << "2. Запустить тестирование\n";
        std::cout << "3. Выход\n";
        std::cout << "-> ";
        std::cin >> choice;

        if (choice == 1) {
            process_file();
        }
        else if (choice == 2) {
            testing();
        }
        else if (choice == 3) {
            break;
        }
        else {
            std::cout << "Неверный выбор. Повторите.\n";
        }
    }

    return 0;
}
