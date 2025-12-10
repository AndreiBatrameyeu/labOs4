#include <windows.h>
#include <iostream>
#include <vector>
#include <string>

int main() {
    std::cout << "=== Browser.exe - Download Manager ===" << std::endl;
    
    // Запрос параметров у пользователя
    int N, M;
    std::cout << "Enter maximum number of simultaneous downloads (N): ";
    std::cin >> N;
    std::cout << "Enter total number of files to download (M > N): ";
    std::cin >> M;
    
    if (M <= N) {
        std::cout << "Error: M must be greater than N!" << std::endl;
        return 1;
    }
    
    // Создание именованных объектов синхронизации
    HANDLE hSemaphore = CreateSemaphoreA(
        NULL,           // атрибуты безопасности по умолчанию
        N,              // начальное значение
        N,              // максимальное значение
        "DownloadSlots" // имя семафора
    );
    
    if (hSemaphore == NULL) {
        std::cerr << "Failed to create semaphore. Error: " << GetLastError() << std::endl;
        return 1;
    }
    
    HANDLE hMutex = CreateMutexA(
        NULL,               // атрибуты безопасности по умолчанию
        FALSE,              // изначально не захвачен
        "LogAccessMutex"    // имя мьютекса
    );
    
    if (hMutex == NULL) {
        std::cerr << "Failed to create mutex. Error: " << GetLastError() << std::endl;
        CloseHandle(hSemaphore);
        return 1;
    }
    
    HANDLE hBrowserClosing = CreateEventA(
        NULL,               // атрибуты безопасности по умолчанию
        TRUE,               // manual-reset
        FALSE,              // начальное состояние - несигнальное
        "BrowserClosingEvent" // имя события
    );
    
    if (hBrowserClosing == NULL) {
        std::cerr << "Failed to create event. Error: " << GetLastError() << std::endl;
        CloseHandle(hSemaphore);
        CloseHandle(hMutex);
        return 1;
    }
    
    // Запуск M экземпляров Downloader.exe
    std::vector<HANDLE> downloaderHandles;
    std::vector<PROCESS_INFORMATION> processInfos;
    
    std::cout << "\nStarting " << M << " downloader processes..." << std::endl;
    
    for (int i = 0; i < M; i++) {
        std::string filename = "file_" + std::to_string(i + 1) + ".txt";
        std::string commandLine = "Downloader.exe \"" + filename + "\"";
        
        STARTUPINFOA si = { sizeof(si) };
        PROCESS_INFORMATION pi;
        
        if (CreateProcessA(
            NULL,                   // имя исполняемого файла (используется commandLine)
            (LPSTR)commandLine.c_str(), // командная строка
            NULL,                   // атрибуты безопасности процесса
            NULL,                   // атрибуты безопасности потока
            FALSE,                  // наследование дескрипторов
            0,                      // флаги создания
            NULL,                   // окружение
            NULL,                   // текущий каталог
            &si,                    // STARTUPINFO
            &pi                     // PROCESS_INFORMATION
        )) {
            downloaderHandles.push_back(pi.hProcess);
            processInfos.push_back(pi);
            
            // Закрываем ненужный дескриптор потока
            CloseHandle(pi.hThread);
        } else {
            std::cerr << "Failed to start downloader " << i << ". Error: " << GetLastError() << std::endl;
        }
    }
    
    std::cout << "\nBrowser is running. Press Enter to close..." << std::endl;
    std::cin.ignore();  // Очистка буфера от предыдущего ввода
    std::cin.get();     // Ожидание нажатия Enter
    
    // Сигнал о закрытии браузера
    std::cout << "\nBrowser is closing. Sending termination signal to all downloads..." << std::endl;
    SetEvent(hBrowserClosing);
    
    // Ожидание завершения всех процессов Downloader.exe
    if (!downloaderHandles.empty()) {
        WaitForMultipleObjects(
            (DWORD)downloaderHandles.size(), // количество дескрипторов
            downloaderHandles.data(),        // массив дескрипторов
            TRUE,                            // ждать завершения всех
            INFINITE                         // бесконечное ожидание
        );
    }
    
    // Закрытие дескрипторов
    for (HANDLE h : downloaderHandles) {
        CloseHandle(h);
    }
    
    CloseHandle(hSemaphore);
    CloseHandle(hMutex);
    CloseHandle(hBrowserClosing);
    
    std::cout << "\nAll downloads completed. Browser exiting." << std::endl;
    return 0;
}