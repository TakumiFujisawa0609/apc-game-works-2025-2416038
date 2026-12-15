#include "Engine/Rendering/ConstantBuffer.h"

#include <cstring>
#include <DxLib.h>

namespace
{
	// 定数バッファの大きさの単位（バイト）
	constexpr int BUFFER_ALIGNMENT = 16;
}

ConstantBuffer::ConstantBuffer()
{
}

ConstantBuffer::~ConstantBuffer()
{
	Release();
}

bool ConstantBuffer::Create(int size)
{
	Release();
	if (size <= 0)
	{
		return false;
	}
	size_ = (size + BUFFER_ALIGNMENT - 1) / BUFFER_ALIGNMENT * BUFFER_ALIGNMENT;
	handle_ = CreateShaderConstantBuffer(size_);
	if (handle_ == -1)
	{
		size_ = 0;
		return false;
	}
	std::memset(GetData(), 0, size_);
	return true;
}

void ConstantBuffer::Release()
{
	if (handle_ != -1)
	{
		DeleteShaderConstantBuffer(handle_);
		handle_ = -1;
	}
	size_ = 0;
}

bool ConstantBuffer::IsValid() const
{
	return handle_ != -1;
}

int ConstantBuffer::GetSize() const
{
	return size_;
}

void* ConstantBuffer::GetData() const
{
	return handle_ != -1 ? GetBufferShaderConstantBuffer(handle_) : nullptr;
}

void ConstantBuffer::Update() const
{
	if (handle_ != -1)
	{
		UpdateShaderConstantBuffer(handle_);
	}
}

void ConstantBuffer::Bind(int slot) const
{
	if (handle_ != -1)
	{
		SetShaderConstantBuffer(handle_, DX_SHADERTYPE_VERTEX, slot);
		SetShaderConstantBuffer(handle_, DX_SHADERTYPE_PIXEL, slot);
	}
}
