#pragma once

// シェーダーに値を渡す定数バッファ（DxLib の CreateShaderConstantBuffer のラッパー）
// GetData() に書き込んで Update() で GPU に送り、Bind() でスロットにセットする。
class ConstantBuffer
{
public:
	ConstantBuffer();
	~ConstantBuffer();

	ConstantBuffer(const ConstantBuffer&) = delete;
	ConstantBuffer& operator=(const ConstantBuffer&) = delete;

	/// <summary>
	/// 作る（すでにあれば作り直す）
	/// </summary>
	/// <param name="size">大きさ（バイト。16 の倍数に切り上げる）</param>
	/// <returns>作れたら true</returns>
	bool Create(int size);

	/// <summary>
	/// 消す
	/// </summary>
	void Release();

	/// <summary>
	/// 作ってあるか
	/// </summary>
	/// <returns>作ってあるなら true</returns>
	bool IsValid() const;

	/// <summary>
	/// 大きさ（バイト）
	/// </summary>
	/// <returns>大きさ（バイト）</returns>
	int GetSize() const;

	/// <summary>
	/// 書き込み先（作っていなければ nullptr）
	/// </summary>
	/// <returns>書き込み先（作っていなければ nullptr）</returns>
	void* GetData() const;

	/// <summary>
	/// 書き込んだ内容を GPU に送る
	/// </summary>
	void Update() const;

	/// <summary>
	/// 頂点シェーダーとピクセルシェーダーの両方の、指定のスロットにセットする
	/// </summary>
	/// <param name="slot">スロット番号（HLSL の register(b4) なら 4）</param>
	void Bind(int slot) const;

private:
	int handle_ = -1;
	int size_ = 0;
};
