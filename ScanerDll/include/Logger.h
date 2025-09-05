#pragma once
#include "pch.h"


//
// TODO
// Ётот файл по хорошему раскидать на CommonFunc, Message, Logs
// Ќо сейчас это не главное
//

namespace logs {

namespace message {

enum class MessageStatus
{
	Normal = 0,
	Error,
	Exception,
	Critical
};

class Message
{
public:


	Message() = delete;
	Message(const Message&&) = delete;
	Message& operator=(const Message&&) = delete;

	Message& operator=(const Message&) = default;
	Message(const Message&) = default;
	~Message() = default;

	explicit Message(_In_ const SYSTEMTIME& st,
		_In_ const std::wstring& moduleName,
		_In_ const MessageStatus status,
		_In_ const std::wstring& funcName,
		_In_ const std::wstring& message);

	// возвращает собранную строку дл€ записи в файл логов
	const std::wstring GetLogMessage() const;

private:
	// конвертаци€ статуса сообщени€ в строку
	const std::wstring GetStatus(_In_ const MessageStatus status) const;

private:
	// статус сообщени€
	MessageStatus status_;

	// врем€ сообщени€
	SYSTEMTIME time_;

	// само сообщение, которое указано дл€ логировани€
	std::wstring message_;

	// им€ функции, котора€ ведет логирование
	std::wstring funcName_;

	// им€ модул€, который пишет лог
	std::wstring moduleName_;
};

}  // namespace message

class MutexLock
{
public:
	MutexLock(_In_ const HANDLE mtx);
	~MutexLock();

private:
	HANDLE mtx_;
};

class LogCreator
{
public:
	LogCreator(const LogCreator&)				= delete;
	LogCreator& operator=(const LogCreator&)	= delete;

	void AddMsg(_In_ const message::Message& msg);

	void Shutdown();

	static LogCreator& GetInstance()
	{
		static LogCreator instance;
		return instance;
	}

	void Init(_In_ const std::wstring& fileName);

private:
	LogCreator();
	~LogCreator();

	void LogWriter();

private:
	// дескриптор файла, в который будет писатьс€ лог
	CHandle file_;

	// им€ файла дл€ логировани€
	std::wstring reportFileName_;

	// статус, есть ли работающие инстансы
	bool isRunning_;

	// очередь из сообщений, которые должны быть записаны в лог
	std::queue<message::Message> messages_;

	// мьютекс дл€ добавлени€ элементов в очередь
	CHandle mtx_;

	// ивент, который устанавливаетс€ при добавлении нового особщени€ в очередь
	CHandle signalEvent_;

	// дескриптор потока, в котором будет выполн€тьс€ функци€ записи лога в файл
	std::thread workThread_;
};

} // namespace logs


class TraceUtils
{
public:
	TraceUtils(const TraceUtils&) = delete;
	TraceUtils& operator=(const TraceUtils&) = delete;

	static TraceUtils& GetInstance()
	{
		static TraceUtils instance;
		return instance;
	}

	void Initialize(_In_ const std::wstring& moduleName);

	// функци€, котора€ создает сообщение с текущим временем и помещает его в лог
	void TraceMsg(_In_ const logs::message::MessageStatus status,
		_In_ const std::wstring& funcName,
		_In_ const std::wstring& message);

private:
	TraceUtils() = default;
	~TraceUtils() = default;

	TraceUtils& operator=(const TraceUtils&&) = delete;

private:
	// им€ модул€, который пишет лог
	std::wstring moduleName_;
};

std::wstring FromatString(_In_ const wchar_t* format, ...);

#define TRACE_FUNC(status, funcName, message) TraceUtils::GetInstance().TraceMsg(status, funcName, message)
#define TRACE_MESSAGE(status, message)	TRACE_FUNC(status, __FUNCTIONW__, message)

#define TRACE(status, format, ...) TRACE_MESSAGE(status, FromatString(format, __VA_ARGS__))

#define TRACE_NORMAL(format, ...)	TRACE(logs::message::MessageStatus::Normal, format, __VA_ARGS__)
#define TRACE_ERROR(format, ...)	TRACE(logs::message::MessageStatus::Error, format, __VA_ARGS__)
#define THROW_ERROR(format, ...)	TRACE(logs::message::MessageStatus::Exception, format, __VA_ARGS__)
#define TRACE_CRITICAL(format, ...)	TRACE(logs::message::MessageStatus::Critical, format, __VA_ARGS__)

class LogInitialaizer
{
public:
	LogInitialaizer(_In_ const std::wstring& moduleName);
	~LogInitialaizer();
};
