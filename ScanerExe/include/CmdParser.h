#pragma once
#include "pch.h"

class CommandLineParser 
{
public:
    CommandLineParser(_In_ int argc, _In_ wchar_t** argv);

    bool HasOption(_In_ const std::wstring& option);

    std::wstring GetOptionValue(_In_ const std::wstring& option,
                                _In_ const std::wstring& defaultValue = L"");

private:

    void ParseArguments();

private:
    std::vector<std::wstring> args_;
    std::map<std::wstring, std::wstring> options_;
};

namespace {

std::wstring toLower(_In_ const std::wstring& str) 
{
    std::wstring result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::towlower);
    return result;
}

} // namespace