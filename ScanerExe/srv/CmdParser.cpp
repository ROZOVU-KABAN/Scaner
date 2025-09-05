#include "CmdParser.h"

CommandLineParser::CommandLineParser(_In_ int argc, _In_ wchar_t* argv[])
{
	for (int i = 0; i < argc; ++i) 
	{
		args_.push_back(argv[i]);
	}
}

bool CommandLineParser::HasOption(_In_ const std::wstring& option) 
{
	ParseArguments();
    return options_.find(toLower(option)) != options_.end();
}

std::wstring CommandLineParser::GetOptionValue(_In_ const std::wstring& option, _In_ const std::wstring& defaultValue) 
{
    ParseArguments();
    auto it = options_.find(toLower(option));

    if (it != options_.end() && !it->second.empty()) 
    {
        return it->second;
    }
    return defaultValue;
}

void CommandLineParser::ParseArguments() 
{

    if (!options_.empty()) 
    {
        // Уже распарсено
        return; 
    }

    // Пропускаем имя программы
    for (size_t i = 1; i < args_.size(); ++i) 
    { 
        std::wstring arg = args_.at(i);

        if (arg.find(L"--") == 0) 
        { 
            // Параметр начинается с --

            // Убираем --
            std::wstring optionName = toLower(arg.substr(2)); 


            std::wstring value{};
            if (i + 1 < args_.size() && args_.at(i + 1).find(L"--") != 0) 
            {
                value = args_.at(i + 1);
                ++i; // Пропускаем значение
            }

            options_[optionName] = value;
        }
        else if (arg.find(L"-") == 0) 
        { 
            //
            // TODO
            // Короткие опции (-h, -v и т.д.)
            //
        }
    }

}
