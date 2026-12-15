#include "Engine/Core/TextEncoding.h"

#include <Windows.h>

namespace TextEncoding
{
	std::wstring Utf8ToWide(const std::string& text)
	{
		if (text.empty())
		{
			return std::wstring();
		}
		const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
		if (length <= 0)
		{
			return std::wstring();
		}
		std::wstring wide(static_cast<size_t>(length), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
		return wide;
	}

	std::string WideToUtf8(const std::wstring& text)
	{
		if (text.empty())
		{
			return std::string();
		}
		const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
		if (length <= 0)
		{
			return std::string();
		}
		std::string utf8(static_cast<size_t>(length), '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), utf8.data(), length, nullptr, nullptr);
		return utf8;
	}
}
