// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include "Scaner.h"
#include "Logger.h"


std::map<std::wstring, std::wstring> ReadCsv(const std::wstring& filename)
{
    // Открываем файл

    //
    // TODO
    // Заменить все открытия файлов на RAII
    //
    std::wifstream file(filename);
    if (!file.is_open()) 
    {
        THROW_ERROR(L"Can't open file %ls", filename.c_str());
    }


    std::map<std::wstring, std::wstring> result;
    std::wstring line;
    while (std::getline(file, line)) 
    {
        // Пропускаем пустые строки
        if (line.empty()) 
        {
            continue;
        }

        size_t delimiter_pos = line.find(L';');
        if (delimiter_pos == std::wstring::npos) 
        {
            // пропуск неверного формата
            TRACE_ERROR(L"Bad format: %ls", line.c_str());
            continue;
        }

        // Извлекаем хеш и вердикт
        std::wstring hash = line.substr(0, delimiter_pos);
        std::wstring verdict = line.substr(delimiter_pos + 1);

        // Добавляем в map
        TRACE_NORMAL(L"Add hash <%ls> with verdict <%ls>", hash.c_str(), verdict.c_str());
        result[hash] = verdict;
    }

    file.close();
    return result;
}

void CreateReport(_In_ const std::map<std::wstring, std::wstring>& malicious, _In_ const size_t total, _In_ const size_t error, _In_ const size_t bad)
{
    std::wcout << L"\nTotal files: " << total << L"\n";
    std::wcout << L"Error processing files: "<< error << L"\n";
    std::wcout << L"Malicious files: " << bad << L"\n\n";

    if (bad < 1)
    {
        return;
    }

    std::wcout << L"=============MALICIOUS FILES====================\n";
    for(const auto& it: malicious)
    {
        std::wcout << it.first.c_str() << L"\t" << it.second.c_str()<<L"\n";
    }
    std::wcout << L"\n\n";
}


extern "C" __declspec(dllexport) void StartScaning(const std::wstring& base, const std::wstring& log, const std::wstring& path)
{
    LogInitialaizer logger(log);
    TRACE_NORMAL(L"Start scanning");
    auto templateTable = ReadCsv(base);
    UNREFERENCED_PARAMETER(log);
    Scaner scaner(path, templateTable);

    CreateReport(scaner.GetMaliciousFiles(),
                 scaner.GetTotalFiels(),
                 scaner.GetErrorFiles(),
                 scaner.GetBadFiles());
}

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved)
{
    UNREFERENCED_PARAMETER(hModule);
    UNREFERENCED_PARAMETER(lpReserved);
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

