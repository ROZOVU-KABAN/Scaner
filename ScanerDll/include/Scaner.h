#pragma once
#include "pch.h"
#include "Logger.h"

namespace fs = std::filesystem;

using TemplateTable = std::map<std::wstring, std::wstring>;
using MaliciousTable = std::map<std::wstring, std::wstring>;

class Scaner 
{
public:
    
    Scaner(_In_ const std::wstring& directoryPath, _In_ TemplateTable& table);

    // использовать только после выполнения сканирования
    MaliciousTable& GetMaliciousFiles()
    {
        return malicious_;
    }

    size_t GetTotalFiels()
    {
        return processFiles_;
    }

    size_t GetErrorFiles()
    {
        return errorFiles_;
    }

    size_t GetBadFiles()
    {
        return badFiles_;
    }

private:
    // Функция для вычисления MD5 хеша файла
    std::wstring CalculateMD5(_In_ const fs::path& filePath);

    // Рекурсивная функция обхода директории
    void ProcessDirectory(_In_ const fs::path& directory);

    // обработка файла
    void ProcessFile(_In_ const fs::path& file);

    void CreateThreads();

private:

    fs::path rootDirectory_;
    TemplateTable table_;

    size_t processFiles_;
    size_t errorFiles_;
    size_t badFiles_;

    MaliciousTable malicious_;
    std::mutex evil_;

    std::vector<std::thread> threads_;
    std::mutex queueMutex_;
    std::condition_variable cv_;
    std::queue<fs::path> fileQueue_;
    std::atomic<bool> done_{ false };
};
