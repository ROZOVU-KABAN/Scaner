#pragma once
#include "pch.h"

#ifdef DLL_EXPORT
#define DLL_API __declspec(dllexport)
#else
#define DLL_API __declspec(dllimport)
#endif

extern "C" DLL_API void StartScaning(const std::wstring&, const std::wstring&, const std::wstring&);