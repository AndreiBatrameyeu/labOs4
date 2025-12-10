#include <windows.h>
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <random>
#include <algorithm>

// Функция для подсчета слов в строке
int countWordsInString(const std::string& str) {
    std::istringstream stream(str);
    int wordCount = 0;
    std::string word;
    
    while (stream >> word) {
        wordCount++;
    }
    
    return wordCount;
}

// Функция для подсчета количества слов в самой длинной строке (ваш вариант)
int countWordsInLongestLine(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return -1; // Ошибка открытия файла
    }
    
    std::string line;
    int maxWords = 0;
    std::string longestLine;
    
    while (std::getline(file, line)) {
        int words = countWordsInString(line);
        if (words > maxWords) {
            maxWords = words;
            longestLine = line;
        }
    }
    
    file.close();
    return maxWords;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: Downloader.exe <filename>" << std::endl;
        return 1;
    }
    
    std::string filename = argv[1];
    DWORD pid = GetCurrentProcessId();
    
    // Открытие именованных объектов синхронизации
    HANDLE hSemaphore = OpenSemaphoreA(
        SEMAPHORE_ALL_ACCESS,
        FALSE,
        "DownloadSlots"
    );
    
    HANDLE hMutex = OpenMutexA(
        MUTEX_ALL_ACCESS,
        FALSE,
        "LogAccessMutex"
    );
    
    HANDLE hBrowserClosing = OpenEventA(
        EVENT_ALL_ACCESS,
        FALSE,
        "BrowserClosingEvent"
    );
    
    if (!hSemaphore || !hMutex || !hBrowserClosing) {
        std::cerr << "[PID: " << pid << "] Failed to open synchronization objects" << std::endl;
        return 1;
    }
    
    // Шаг 1: Ожидание в очереди с проверкой закрытия браузера
    HANDLE waitHandles[2] = { hBrowserClosing, hSemaphore };
    DWORD waitResult = WaitForMultipleObjects(2, waitHandles, FALSE, INFINITE);
    
    if (waitResult == WAIT_OBJECT_0) {
        // Сработало событие закрытия браузера
        WaitForSingleObject(hMutex, INFINITE);
        std::cout << "[PID: " << pid << "] Download cancelled (browser closing): " << filename << std::endl;
        ReleaseMutex(hMutex);
        
        CloseHandle(hSemaphore);
        CloseHandle(hMutex);
        CloseHandle(hBrowserClosing);
        return 0;
    }
    
    // Слот получен, продолжаем загрузку
    // Шаг 2: Начало загрузки
    WaitForSingleObject(hMutex, INFINITE);
    std::cout << "[PID: " << pid << "] Connection established. Starting download of '" 
              << filename << "'..." << std::endl;
    ReleaseMutex(hMutex);
    
    // Имитация времени загрузки (случайное время от 1 до 3 секунд)
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(1000, 3000);
    Sleep(dist(gen));
    
    // Шаг 2d: Имитация обработки скачанного файла (ваш индивидуальный вариант)
    // В реальной системе здесь был бы реальный файл
    // Для демонстрации создаем временный файл с некоторым содержимым
    std::string tempFilename = "temp_download_" + std::to_string(pid) + ".txt";
    std::ofstream tempFile(tempFilename);
    if (tempFile.is_open()) {
        // Генерируем случайные строки для демонстрации
        std::vector<std::string> sampleLines = {
            "1word",
            "2 words",
            "3 three words",
            "4 4 4 words",
            "5 + 1 -1 words",
            "a ab abc abcd abcde abcdef abcdef abcdefg abcdefgh abcdefghi"
        };
        
        // Перемешиваем строки для разнообразия
        std::shuffle(sampleLines.begin(), sampleLines.end(), gen);
        
        // Записываем 3-5 случайных строк
        std::uniform_int_distribution<> lineDist(3, 5);
        int numLines = lineDist(gen);
        
        for (int i = 0; i < numLines; i++) {
            tempFile << sampleLines[i] << std::endl;
        }
        tempFile.close();
        
        // Выполняем задачу по варианту: подсчет слов в самой длинной строке
        int result = countWordsInLongestLine(tempFilename);
        
        WaitForSingleObject(hMutex, INFINITE);
        if (result >= 0) {
            std::cout << "[PID: " << pid << "] File processing: Found " << result 
                      << " words in the longest line of '" << filename << "'" << std::endl;
        } else {
            std::cout << "[PID: " << pid << "] File processing: Error analyzing '" 
                      << filename << "'" << std::endl;
        }
        ReleaseMutex(hMutex);
        
        // Удаляем временный файл
        DeleteFileA(tempFilename.c_str());
    }
    
    // Шаг 2f-h: Завершение обработки
    WaitForSingleObject(hMutex, INFINITE);
    std::cout << "[PID: " << pid << "] File '" << filename 
              << "' processed successfully." << std::endl;
    ReleaseMutex(hMutex);
    
    // Шаг 3: Освобождение слота
    ReleaseSemaphore(hSemaphore, 1, NULL);
    
    // Закрытие дескрипторов
    CloseHandle(hSemaphore);
    CloseHandle(hMutex);
    CloseHandle(hBrowserClosing);
    
    return 0;
}