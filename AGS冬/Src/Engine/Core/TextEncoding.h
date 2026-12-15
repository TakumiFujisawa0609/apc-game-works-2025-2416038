#pragma once

#include <string>

// 文字コードの変換
// ソースの文字列は UTF-8、DxLib（Unicode 版）と Windows API はワイド文字列（UTF-16）なので、渡すときに変換する。
namespace TextEncoding
{
	/// <summary>
	/// UTF-8 の文字列をワイド文字列（UTF-16）にする
	/// </summary>
	/// <param name="text">UTF-8 の文字列</param>
	/// <returns>ワイド文字列</returns>
	std::wstring Utf8ToWide(const std::string& text);

	/// <summary>
	/// UTF-16 のワイド文字列を UTF-8 の文字列にする
	/// </summary>
	/// <param name="text">ワイド文字列</param>
	/// <returns>UTF-8 の文字列</returns>
	std::string WideToUtf8(const std::wstring& text);
}
