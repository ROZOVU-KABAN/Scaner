#include "pch.h"
#include "Scaner.h"

//
// TODO
// Если будет время - использовать нормальный вариант MD5
//

#pragma warning(disable : 4996)
#define OPENSSL_SUPPRESS_DEPRECATED


Scaner::Scaner(_In_ const std::wstring& directory, _In_ TemplateTable& table)
	: rootDirectory_(directory)
    , table_(std::move(table))
    , processFiles_(0)
    , errorFiles_(0)
    , badFiles_(0)
{
    if (!fs::exists(rootDirectory_) || !fs::is_directory(rootDirectory_))
    {
        THROW_ERROR(L"Error path: %ls", rootDirectory_.c_str());
    }

    CreateThreads();
    ProcessDirectory(rootDirectory_);
}

std::wstring Scaner::CalculateMD5(_In_ const fs::path& filePath)
{
    std::wifstream file(filePath, std::ios::binary);
    if (!file) 
    {
        const auto error = GetLastError();
        //
        // Не удалось открыть файл
        // По ТЗ нужно подолжить работу без паднеий
        // Просто сообщить о проблеме
        //
        TRACE_ERROR(L"Can't open file. Code <0x%08X>", error);
        return {};
    }

    MD5_CTX md5Context;
    MD5_Init(&md5Context);

    wchar_t buffer[4096];
    while (file.read(buffer, sizeof(buffer) / sizeof(wchar_t)) || file.gcount() > 0)
    {
        MD5_Update(&md5Context, buffer, file.gcount() );
    }

    unsigned char result[MD5_DIGEST_LENGTH];
    MD5_Final(result, &md5Context);

    // Конвертируем байты в hex строку
    std::wstring hash;
    wchar_t hex[3];
    for (int i = 0; i < MD5_DIGEST_LENGTH; ++i)
    {
        swprintf(hex, sizeof(hex) / sizeof(wchar_t), L"%02x", result[i]);
        hash += hex;
    }
    TRACE_NORMAL(L"Hash for file <%ls>: <%ls>", filePath.c_str(), hash.c_str());
    return hash;
}

void Scaner::ProcessDirectory(_In_ const fs::path& directory)
{
    try 
    {
        // Добавляем файлы в очередь
        for (const auto& entry : fs::recursive_directory_iterator(directory,
                                 fs::directory_options::skip_permission_denied))
        {
            try
            {
                if (!entry.is_regular_file())
                {
                    TRACE_NORMAL(L"Find directory <%ls>, skeep.", entry.path().c_str());
                    continue;
                }

                {
                    std::lock_guard<std::mutex> lock(queueMutex_);
                    fileQueue_.push(entry.path());
                }
                cv_.notify_one();
            }
            catch (const fs::filesystem_error& e)
            {
                // Обрабатываем ошибки для конкретного файла/папки, но продолжаем
                TRACE_NORMAL(L"Error accessing <%ls>: %ls. Continuing...", entry.path().c_str(), e.what());
                continue;
            }
            catch (...)
            {
                TRACE_NORMAL(L"Unknown error accessing <%ls>. Continuing...", entry.path().c_str());
                continue;
            }
        }

        // Сигнализируем о завершении
        done_ = true;
        cv_.notify_all();

        // Дожидаемся завершения всех потоков
        for (auto& thread : threads_) 
        {
            if (thread.joinable())
            {
                thread.join();
            }
        }
    }
    catch (const fs::filesystem_error& e)
    {
        const auto error = GetLastError();
        // если ошибка тут, то что-то сильно пошло не так
        THROW_ERROR(L"Filesystem error code <0x%08X>: %ls", error, e.what());
    }
    catch (...)
    {
        THROW_ERROR(L"Unexpected error");
    }
}

void Scaner::ProcessFile(_In_ const fs::path& file)
{
    TRACE_NORMAL(L"Process file <%ls>", file.c_str());
    try
    {
        ++processFiles_;
        std::wstring hash = CalculateMD5(file);
        
        //
        // Если хеш пустой, то не смогли открыть файл
        // По ТЗ сказано просто вывести число таких файлов, без уточнения причины
        // Поэтому достаточно знать просто о наличие хеша - причина не важнка
        //
        if (hash.empty())
        {
            TRACE_ERROR(L"Empty hash for file <%ls>", file.c_str());
            ++errorFiles_;
            return;
        }


        //
        // Так как std::map потокобезопасна при чтении, 
        // и так как данные в table_ не изменяются,
        // то работаю без синхронизации потоков
        //

        const auto it = table_.find(hash);
        if (table_.end() == it)
        {
            TRACE_NORMAL(L"File %ls is normal", file.c_str());
            return;
        }
            TRACE_ERROR(L"File %ls hash bad hash: <%ls>", file.c_str(), hash.c_str());
            TRACE_ERROR(L"File %ls is %ls", file.c_str(), it->second.c_str());
            ++badFiles_;

            {
                std::lock_guard lock(evil_);
                malicious_[file.c_str()] = it->second.c_str();
            }

            return;
    }
    catch (const std::exception& e)
    {
        TRACE_ERROR(L"Error processing file %ls: %ls",file.c_str(),e.what());
    }
    catch (...)
    {
        TRACE_ERROR(L"Unexpected error");
    }
}

void Scaner::CreateThreads()
{
    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0)
    {
        numThreads = 4;
    }
    TRACE_NORMAL(L"Using %d threads", numThreads);

    // Функция для рабочих потоков
    auto worker = [&]() {
        while (true) 
        {
            fs::path path;
            {
                std::unique_lock<std::mutex> lock(queueMutex_);
                cv_.wait(lock, [&]() { return !fileQueue_.empty() || done_; });

                if (fileQueue_.empty() && done_) 
                {
                    return;
                }

                if (!fileQueue_.empty())
                {
                    path = fileQueue_.front();
                    fileQueue_.pop();
                }
            }

            if (!path.empty()) 
            {
                ProcessFile(path);
            }
        } };

    for (unsigned int i = 0; i < numThreads; ++i)
    {
        threads_.emplace_back(worker);
    }
}
