#include "pch.h"
#include "Logger.h"

namespace logs {

namespace {

std::wstring SystemTimeToWstring(_In_ const SYSTEMTIME& st)
{
	std::wstringstream ss;
	ss << std::setw(2) << st.wHour << L":"
		<< std::setw(2) << st.wMinute << L":"
		<< std::setw(2) << std::setfill(L'0') << st.wSecond << L":"
		<< std::setw(3) << st.wMilliseconds << L" "
		<< std::setw(2) << st.wDay << L"-"
		<< std::setw(2) << std::setfill(L'0') << st.wMonth << L"-"
		<< std::setw(2) << (st.wYear - 2000);
	return ss.str();
}

}

message::Message::Message(_In_ const SYSTEMTIME& st,
	_In_ const std::wstring& moduleName,
	_In_ const MessageStatus status,
	_In_ const std::wstring& funcName,
	_In_ const std::wstring& message)
	: time_(st)
	, status_(status)
	, funcName_(funcName)
	, message_(message)
	, moduleName_(moduleName)
{
}

const std::wstring message::Message::GetLogMessage() const
{
	std::wstring logMsg;
	logMsg.append(SystemTimeToWstring(time_) + L" ");
	logMsg.append(moduleName_ + L" ");
	logMsg.append(L"<" + GetStatus(status_) + L"> ");
	logMsg.append(funcName_ + L": ");
	logMsg.append(message_ + L"\n");
	return logMsg;
}

const std::wstring message::Message::GetStatus(_In_ const MessageStatus status) const
{
	static const std::map<MessageStatus, std::wstring> msgStatus{
		{MessageStatus::Normal, L"Normal"},
		{MessageStatus::Error, L"Error"},
		{MessageStatus::Critical, L"Critical"},
		{MessageStatus::Exception, L"Exception"},
	};

	const auto it = msgStatus.find(status);
	if (msgStatus.end() == it)
	{
		throw ERROR_INVALID_DATA;
	}
	return it->second;
}

LogCreator::LogCreator()
	: isRunning_(true)
{
}

void LogCreator::Init(_In_ const std::wstring& fileName)
{
	reportFileName_ = fileName;
	// проверка существования требуемой директории
	const auto fullPath = reportFileName_;

	// открытие файла для записи
	HANDLE file = CreateFileW(fullPath.c_str(),
		FILE_APPEND_DATA,
		NULL,
		NULL,
		OPEN_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		NULL);
	if (INVALID_HANDLE_VALUE == file)
	{
		DWORD error = ::GetLastError();
		std::wcout << L"Error on creating file - " << error << L"\n";
		isRunning_ = false;
		throw error;
	}
	file_.Attach(file);

	// создание мьютекса
	HANDLE mutex = CreateMutex(NULL, FALSE, NULL);
	if (NULL == mutex)
	{
		DWORD error = ::GetLastError();
		std::wcout << L"Error creating mutex - " << error << L"\n";
		isRunning_ = false;
		throw error;
	}
	mtx_.Attach(mutex);

	// создание ивента для сигнализации о добавлении события
	HANDLE event = CreateEvent(NULL, FALSE, FALSE, NULL);
	if (NULL == event)
	{
		DWORD error = ::GetLastError();
		std::wcout << L"Error creating event - " << error << L"\n";
		isRunning_ = false;
		throw error;
	}
	signalEvent_.Attach(event);

	// создание рабочего потока 
	workThread_ = std::thread([this]() { this->LogWriter(); });
}

LogCreator::~LogCreator()
{
	Shutdown();
}

void LogCreator::LogWriter()
{
	while (true)
	{
		WaitForSingleObject(signalEvent_, static_cast<DWORD>(INFINITY));

		std::queue<message::Message> localQueue;
		{
			MutexLock lock(mtx_);
			if (!isRunning_ && messages_.empty())
			{
				break;
			}
			std::swap(localQueue, messages_);
		}

		if (!isRunning_ && localQueue.empty())
		{
			break;
		}

		while (!localQueue.empty())
		{
			const auto msg = localQueue.front().GetLogMessage();
			DWORD bytesWrite = 0;
			const auto status = WriteFile(file_, msg.c_str(), static_cast<DWORD>(msg.size() * sizeof(wchar_t)), &bytesWrite, nullptr);
			if (TRUE != status)
			{
				std::wcout << L"Error write data on file\n";
			}
			localQueue.pop();
		}
	}
}

void LogCreator::AddMsg(_In_ const message::Message& msg)
{
	// push_back у queue не потокобезопасна, поэтому делаю обертку из мьютексов
	{
		MutexLock lock(mtx_);
		messages_.push(msg);
	}
	SetEvent(signalEvent_);
}

void LogCreator::Shutdown()
{
	isRunning_ = false;
	// пробуждение потока для завершения работы
	SetEvent(signalEvent_);
	if (workThread_.joinable()) {
		workThread_.join();
	}
}

MutexLock::MutexLock(_In_ const HANDLE mtx)
	: mtx_(mtx)
{
	WaitForSingleObject(mtx_, INFINITE);
}

MutexLock::~MutexLock()
{
	ReleaseMutex(mtx_);
}
} // namespace logs


void TraceUtils::Initialize(_In_ const std::wstring& moduleName)
{
	setlocale(LC_ALL, "Russian_Russia.1251");
	std::locale::global(std::locale(""));
	moduleName_ = moduleName;

	logs::LogCreator::GetInstance().Init(moduleName_);
}

void TraceUtils::TraceMsg(_In_ const logs::message::MessageStatus status,
	_In_ const std::wstring& funcName,
	_In_ const std::wstring& message)
{
	SYSTEMTIME st;
	GetSystemTime(&st);
	logs::message::Message msg(st, moduleName_, status, funcName, message);
	logs::LogCreator::GetInstance().AddMsg(msg);
}

LogInitialaizer::LogInitialaizer(_In_ const std::wstring& moduleName)
{
	TraceUtils::GetInstance().Initialize(moduleName);
}

LogInitialaizer::~LogInitialaizer()
{
	logs::LogCreator::GetInstance().Shutdown();
}

std::wstring FromatString(_In_ const wchar_t* format, ...)
{
	va_list args;
	va_start(args, format);

	// Определяем необходимый размер буфера
	va_list args_copy;
	va_copy(args_copy, args);
	const int size = vswprintf(nullptr, 0, format, args_copy) + 1; // +1 для '\0'
	va_end(args_copy);

	if (size <= 0)
	{
		va_end(args);
		throw std::runtime_error("Error forming string");
	}

	// Выделяем буфер нужного размера
	std::vector<wchar_t> buffer(size);

	// Форматируем строку
	if (vswprintf(buffer.data(), size, format, args) < 0)
	{
		va_end(args);
		throw std::runtime_error("Error write format string");
	}
	va_end(args);

	return std::wstring(buffer.data());
}