#include "Engine/Rendering/Shader.h"

#include <algorithm>
#include <DxLib.h>
#include "Engine/Core/TextEncoding.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Rendering/ShaderReflection.h"

std::map<std::string, std::unique_ptr<Shader>> Shader::shaders_;
std::unique_ptr<Shader> Shader::errorShader_;
float Shader::lastCheckTime_ = 0.0f;
int Shader::nextId_ = 0;

namespace
{
	// エラー用シェーダーの名前
	constexpr const char* ERROR_SHADER_NAME = "Error";

	/// <summary>
	/// UTF-8 のパスをファイルシステムのパスにする
	/// </summary>
	/// <param name="path">パス（UTF-8）</param>
	/// <returns>ファイルシステムのパス</returns>
	std::filesystem::path ToPath(const std::string& path)
	{
		return std::filesystem::path(TextEncoding::Utf8ToWide(path));
	}

	/// <summary>
	/// ファイルがあるか
	/// </summary>
	/// <param name="path">パス（UTF-8）</param>
	/// <returns>あれば true</returns>
	bool Exists(const std::string& path)
	{
		std::error_code error;
		return std::filesystem::is_regular_file(ToPath(path), error);
	}

	/// <summary>
	/// ファイルの更新時刻を取得する
	/// </summary>
	/// <param name="path">パス（UTF-8）</param>
	/// <param name="outTime">更新時刻</param>
	/// <returns>取得できたら true</returns>
	bool GetWriteTime(const std::string& path, std::filesystem::file_time_type& outTime)
	{
		std::error_code error;
		outTime = std::filesystem::last_write_time(ToPath(path), error);
		return !error;
	}

	/// <summary>
	/// 名前の後ろが決まった文字列で終わっているか
	/// </summary>
	/// <param name="text">文字列</param>
	/// <param name="suffix">終わりの文字列</param>
	/// <returns>終わっていれば true</returns>
	bool EndsWith(const std::string& text, const std::string& suffix)
	{
		return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
	}
}

Shader::Shader(const std::string& name, bool isPostEffect, const std::string& vertexPath, const std::string& pixelPath)
	: id_(++nextId_)
	, name_(name)
	, isPostEffect_(isPostEffect)
	, vertexPath_(vertexPath)
	, pixelPath_(pixelPath)
{
}

Shader::~Shader()
{
	ReleaseHandles();
}

Shader* Shader::Find(const std::string& name)
{
	return FindOrLoad(name, false);
}

Shader* Shader::FindPostEffect(const std::string& name)
{
	return FindOrLoad(name, true);
}

Shader* Shader::FindOrLoad(const std::string& name, bool isPostEffect)
{
	const std::string folder = isPostEffect ? POST_EFFECT_FOLDER : "";
	const std::string key = folder + name;
	const auto found = shaders_.find(key);
	if (found != shaders_.end())
	{
		return found->second.get();
	}

	// 専用の頂点シェーダーが無ければ既定のものを使う
	const std::string directory = std::string(DIRECTORY) + folder;
	std::string vertexPath = directory + name + VERTEX_SUFFIX + VERTEX_EXTENSION;
	if (!Exists(vertexPath))
	{
		vertexPath = directory + (isPostEffect ? POST_EFFECT_VERTEX_SHADER : MESH_VERTEX_SHADER) + VERTEX_EXTENSION;
	}
	const std::string pixelPath = directory + name + PIXEL_SUFFIX + PIXEL_EXTENSION;

	std::unique_ptr<Shader> shader(new Shader(name, isPostEffect, vertexPath, pixelPath));
	if (!shader->Reload())
	{
		Debug::LogError("シェーダーを使えません（マゼンタで描きます）: " + key + "\n" + shader->GetErrorMessage());
	}
	Shader* result = shader.get();
	shaders_[key] = std::move(shader);
	return result;
}

Shader* Shader::GetErrorShader()
{
	if (errorShader_ == nullptr)
	{
		errorShader_.reset(new Shader(ERROR_SHADER_NAME, false,
			std::string(DIRECTORY) + MESH_VERTEX_SHADER + VERTEX_EXTENSION,
			std::string(DIRECTORY) + ERROR_PIXEL_SHADER + PIXEL_EXTENSION));
		if (!errorShader_->Reload())
		{
			Debug::LogError("エラー用シェーダーを読めませんでした（ビルドしたか確認してください）\n" + errorShader_->GetErrorMessage());
		}
	}
	return errorShader_.get();
}

int Shader::ReloadChanged()
{
	const float now = Time::GetUnscaledTime();
	if (now - lastCheckTime_ < RELOAD_CHECK_INTERVAL && now >= lastCheckTime_)
	{
		return 0;
	}
	lastCheckTime_ = now;

	int reloadedCount = 0;
	for (const auto& pair : shaders_)
	{
		Shader* shader = pair.second.get();
		if (!shader->IsModified())
		{
			continue;
		}
		if (shader->Reload())
		{
			Debug::Log("シェーダーを読み直しました: " + pair.first);
		}
		else
		{
			Debug::LogError("シェーダーを読み直せませんでした（前のものを使い続けます）: " + pair.first + "\n" + shader->GetErrorMessage());
		}
		++reloadedCount;
	}
	return reloadedCount;
}

void Shader::ReloadAll()
{
	int errorCount = 0;
	for (const auto& pair : shaders_)
	{
		if (!pair.second->Reload())
		{
			Debug::LogError("シェーダーを読めませんでした: " + pair.first + "\n" + pair.second->GetErrorMessage());
			++errorCount;
		}
	}
	Debug::Log("シェーダーを全部読み直しました（" + std::to_string(shaders_.size()) + " 個、失敗 " + std::to_string(errorCount) + " 個）");
}

void Shader::UnloadAll()
{
	shaders_.clear();
	errorShader_.reset();
}

std::vector<Shader*> Shader::GetAll()
{
	std::vector<Shader*> result;
	result.reserve(shaders_.size());
	for (int pass = 0; pass < 2; ++pass)
	{
		for (const auto& pair : shaders_)
		{
			if (pair.second->IsPostEffect() == (pass == 1))
			{
				result.push_back(pair.second.get());
			}
		}
	}
	return result;
}

std::vector<std::string> Shader::FindShaderNames()
{
	std::vector<std::string> names = FindPixelShaderNames("");
	names.erase(std::remove(names.begin(), names.end(), ERROR_SHADER_NAME), names.end());
	return names;
}

std::vector<std::string> Shader::FindPostEffectNames()
{
	return FindPixelShaderNames(POST_EFFECT_FOLDER);
}

std::vector<std::string> Shader::FindPixelShaderNames(const std::string& folder)
{
	std::vector<std::string> result;
	const std::string suffix = std::string(PIXEL_SUFFIX) + PIXEL_EXTENSION;
	std::error_code error;
	for (std::filesystem::directory_iterator it(ToPath(std::string(DIRECTORY) + folder), error), end; !error && it != end; it.increment(error))
	{
		if (!it->is_regular_file())
		{
			continue;
		}
		const std::u8string fileName = it->path().filename().u8string();
		const std::string name(fileName.begin(), fileName.end());
		if (EndsWith(name, suffix))
		{
			result.push_back(name.substr(0, name.size() - suffix.size()));
		}
	}
	std::sort(result.begin(), result.end());
	return result;
}

bool Shader::Reload()
{
	WatchFiles();

	std::vector<unsigned char> vertexCode;
	std::vector<unsigned char> pixelCode;
	const bool isVertexRead = ShaderReflection::ReadFile(vertexPath_, vertexCode);
	const bool isPixelRead = ShaderReflection::ReadFile(pixelPath_, pixelCode);
	if (!isVertexRead || !isPixelRead)
	{
		hasError_ = true;
		errorMessage_ = "ファイルを読めません（ビルドしたか、名前が合っているか確認してください）:";
		errorMessage_ += isVertexRead ? "" : " " + vertexPath_;
		errorMessage_ += isPixelRead ? "" : " " + pixelPath_;
		return false;
	}

	// 中身（MaterialBuffer の値・テクスチャ）を調べる
	std::vector<ShaderProperty> properties;
	std::vector<ShaderTextureSlot> textureSlots;
	int bufferSize = 0;
	if (!ShaderReflection::Reflect(vertexCode, MATERIAL_BUFFER_NAME, properties, textureSlots, bufferSize)
		|| !ShaderReflection::Reflect(pixelCode, MATERIAL_BUFFER_NAME, properties, textureSlots, bufferSize))
	{
		hasError_ = true;
		errorMessage_ = "シェーダーのファイルとして読めません（書き込み中か、壊れています）";
		return false;
	}
	std::sort(properties.begin(), properties.end(), [](const ShaderProperty& a, const ShaderProperty& b) { return a.offset < b.offset; });
	std::sort(textureSlots.begin(), textureSlots.end(), [](const ShaderTextureSlot& a, const ShaderTextureSlot& b) { return a.slot < b.slot; });

	// DxLib のシェーダーハンドルを作る
	const int vertexShader = LoadVertexShaderFromMem(vertexCode.data(), static_cast<int>(vertexCode.size()));
	const int pixelShader = LoadPixelShaderFromMem(pixelCode.data(), static_cast<int>(pixelCode.size()));
	if (vertexShader == -1 || pixelShader == -1)
	{
		if (vertexShader != -1)
		{
			DeleteShader(vertexShader);
		}
		if (pixelShader != -1)
		{
			DeleteShader(pixelShader);
		}
		hasError_ = true;
		errorMessage_ = "DxLib がシェーダーを作れませんでした（頂点 / ピクセルの取り違えか、Direct3D 11 で動いていない）";
		return false;
	}

	ReleaseHandles();
	vertexShader_ = vertexShader;
	pixelShader_ = pixelShader;
	properties_ = std::move(properties);
	textureSlots_ = std::move(textureSlots);
	if (bufferSize > 0)
	{
		materialBuffer_.Create(bufferSize);
	}
	else
	{
		materialBuffer_.Release();
	}
	hasError_ = false;
	errorMessage_.clear();
	++version_;
	return true;
}

const std::string& Shader::GetName() const
{
	return name_;
}

bool Shader::IsPostEffect() const
{
	return isPostEffect_;
}

const std::string& Shader::GetVertexPath() const
{
	return vertexPath_;
}

const std::string& Shader::GetPixelPath() const
{
	return pixelPath_;
}

bool Shader::IsValid() const
{
	return vertexShader_ != -1 && pixelShader_ != -1;
}

bool Shader::HasError() const
{
	return hasError_;
}

const std::string& Shader::GetErrorMessage() const
{
	return errorMessage_;
}

int Shader::GetId() const
{
	return id_;
}

int Shader::GetVersion() const
{
	return version_;
}

int Shader::GetVertexShaderHandle() const
{
	return vertexShader_;
}

int Shader::GetPixelShaderHandle() const
{
	return pixelShader_;
}

const std::vector<ShaderProperty>& Shader::GetProperties() const
{
	return properties_;
}

const ShaderProperty* Shader::FindProperty(const std::string& name) const
{
	for (const ShaderProperty& property : properties_)
	{
		if (property.name == name)
		{
			return &property;
		}
	}
	return nullptr;
}

const std::vector<ShaderTextureSlot>& Shader::GetTextureSlots() const
{
	return textureSlots_;
}

int Shader::FindTextureSlot(const std::string& name) const
{
	for (const ShaderTextureSlot& texture : textureSlots_)
	{
		if (texture.name == name)
		{
			return texture.slot;
		}
	}
	return -1;
}

const ConstantBuffer& Shader::GetMaterialBuffer() const
{
	return materialBuffer_;
}

void Shader::WatchFiles()
{
	// 読めなかったときも、ファイルができたら読み直せるように両方とも見張る
	watchedFiles_.clear();
	for (const std::string& file : { vertexPath_, pixelPath_ })
	{
		std::filesystem::file_time_type time{};
		GetWriteTime(file, time);
		watchedFiles_.emplace_back(file, time);
	}
}

bool Shader::IsModified() const
{
	for (const auto& pair : watchedFiles_)
	{
		std::filesystem::file_time_type time{};
		if (GetWriteTime(pair.first, time) && time != pair.second)
		{
			return true;
		}
	}
	return false;
}

void Shader::ReleaseHandles()
{
	if (vertexShader_ != -1)
	{
		DeleteShader(vertexShader_);
		vertexShader_ = -1;
	}
	if (pixelShader_ != -1)
	{
		DeleteShader(pixelShader_);
		pixelShader_ = -1;
	}
}
