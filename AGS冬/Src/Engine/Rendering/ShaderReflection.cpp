#include "Engine/Rendering/ShaderReflection.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <Windows.h>
#include <d3dcompiler.h>
#include <d3d11shader.h>
#include <wrl/client.h>
#include "Engine/Core/TextEncoding.h"

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

using Microsoft::WRL::ComPtr;

bool ShaderReflection::ReadFile(const std::string& path, std::vector<unsigned char>& outBytes)
{
	std::ifstream stream(std::filesystem::path(TextEncoding::Utf8ToWide(path)), std::ios::binary);
	if (!stream)
	{
		return false;
	}
	outBytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
	return !outBytes.empty();
}

bool ShaderReflection::Reflect(
	const std::vector<unsigned char>& bytecode,
	const std::string& bufferName,
	std::vector<ShaderProperty>& outProperties,
	std::vector<ShaderTextureSlot>& outTextures,
	int& outBufferSize)
{
	ComPtr<ID3D11ShaderReflection> reflection;
	if (FAILED(D3DReflect(bytecode.data(), bytecode.size(), IID_ID3D11ShaderReflection, reinterpret_cast<void**>(reflection.GetAddressOf()))))
	{
		return false;
	}
	D3D11_SHADER_DESC shaderDesc = {};
	if (FAILED(reflection->GetDesc(&shaderDesc)))
	{
		return false;
	}

	// 定数バッファの変数（使われていない変数も載っている）
	ID3D11ShaderReflectionConstantBuffer* buffer = reflection->GetConstantBufferByName(bufferName.c_str());
	D3D11_SHADER_BUFFER_DESC bufferDesc = {};
	if (buffer != nullptr && SUCCEEDED(buffer->GetDesc(&bufferDesc)))
	{
		outBufferSize = (std::max)(outBufferSize, static_cast<int>(bufferDesc.Size));
		for (UINT i = 0; i < bufferDesc.Variables; ++i)
		{
			ID3D11ShaderReflectionVariable* variable = buffer->GetVariableByIndex(i);
			D3D11_SHADER_VARIABLE_DESC variableDesc = {};
			D3D11_SHADER_TYPE_DESC typeDesc = {};
			if (FAILED(variable->GetDesc(&variableDesc)) || FAILED(variable->GetType()->GetDesc(&typeDesc)))
			{
				continue;
			}
			const bool isFloat = typeDesc.Type == D3D_SVT_FLOAT;
			const bool isScalarOrVector = typeDesc.Class == D3D_SVC_SCALAR || typeDesc.Class == D3D_SVC_VECTOR;
			if (!isFloat || !isScalarOrVector || typeDesc.Elements > 0)
			{
				continue;
			}
			const std::string name = variableDesc.Name;
			const auto found = std::find_if(outProperties.begin(), outProperties.end(),
				[&](const ShaderProperty& property) { return property.name == name; });
			if (found != outProperties.end())
			{
				continue;
			}

			ShaderProperty property;
			property.name = name;
			property.offset = static_cast<int>(variableDesc.StartOffset);
			property.componentCount = static_cast<int>(typeDesc.Columns);
			if (property.componentCount == 1)
			{
				property.type = SHADER_PROPERTY_TYPE::SCALAR;
			}
			else if (property.componentCount >= 3 && name.find("Color") != std::string::npos)
			{
				property.type = SHADER_PROPERTY_TYPE::COLOR;
			}
			else
			{
				property.type = SHADER_PROPERTY_TYPE::VECTOR4;
			}
			if (variableDesc.DefaultValue != nullptr)
			{
				const size_t size = std::min<size_t>(variableDesc.Size, sizeof(property.defaultValue));
				std::memcpy(property.defaultValue.data(), variableDesc.DefaultValue, size);
			}
			outProperties.push_back(property);
		}
	}

	// テクスチャ
	for (UINT i = 0; i < shaderDesc.BoundResources; ++i)
	{
		D3D11_SHADER_INPUT_BIND_DESC bindDesc = {};
		if (FAILED(reflection->GetResourceBindingDesc(i, &bindDesc)) || bindDesc.Type != D3D_SIT_TEXTURE)
		{
			continue;
		}
		const std::string name = bindDesc.Name;
		const auto found = std::find_if(outTextures.begin(), outTextures.end(),
			[&](const ShaderTextureSlot& texture) { return texture.name == name; });
		if (found == outTextures.end())
		{
			outTextures.push_back(ShaderTextureSlot{ name, static_cast<int>(bindDesc.BindPoint) });
		}
	}
	return true;
}
