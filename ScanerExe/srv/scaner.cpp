#include "pch.h"
#include "Names.h"
#include "CmdParser.h"
#include "Timer.h"

struct WorkingData
{
    std::wstring base;
    std::wstring log;
    std::wstring path;
};

// Объявление функции из DLL
extern "C" __declspec(dllimport) void StartScaning(const std::wstring&, const std::wstring&, const std::wstring&);

void Scaning(_In_ const WorkingData& data)
{
    HMODULE hDll = LoadLibraryW(k_ScanDllName);
    if (!hDll)
    {
        std::wcout << L"Failed to load DLL!\n";
        throw ERROR_FILE_NOT_FOUND;
    }

    auto scaningdll = (void(*)(const std::wstring&, const std::wstring&, const std::wstring&))GetProcAddress(hDll, "StartScaning");
    if (!scaningdll)
    {
        std::wcout << "Function not found!" << std::endl;
        FreeLibrary(hDll);
        throw ERROR_FILE_NOT_FOUND;
    }
    scaningdll(data.base,data.log, data.path);

    FreeLibrary(hDll);
}

int wmain(int argc, wchar_t* argv[])
{
    TimeTracker tracker;
    setlocale(LC_ALL, "ru");
    CommandLineParser cmd(argc, argv);

    WorkingData data;

    //
    // TODO
    // Вынести это в отдельную функцию
    //
    if (!cmd.HasOption(cmd::k_Base))
    {
        std::wcout << L"Error. Can't find " << cmd::k_Base << " in cmd\n";
        return S_FALSE;
    }
    data.base = cmd.GetOptionValue(cmd::k_Base);

    if (!cmd.HasOption(cmd::k_log))
    {
        std::wcout << L"Error. Can't find "<< cmd::k_log<<" in cmd\n";
        return S_FALSE;
    }
    data.log = cmd.GetOptionValue(cmd::k_log);

    if (!cmd.HasOption(cmd::k_path))
    {
        std::wcout << L"Error. Can't find " << cmd::k_path << " in cmd\n";
        return S_FALSE;
    }
    data.path = cmd.GetOptionValue(cmd::k_path);



    try
    {
        Scaning(data);
        return S_OK;
    }
    catch (const std::exception& e)
    {
        std::wcout << L"Catch error: " << e.what() << L"\n";
        return S_FALSE;
    }
    catch (...)
    {
        std::wcout << L"Catch unexpected error\n";
        return S_FALSE;
    }
}

