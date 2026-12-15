#include "Engine/Core/Resources.h"

#include <filesystem>
#include <DxLib.h>
#include "Engine/Animation/AnimationClip.h"
#include "Engine/Audio/AudioClip.h"
#include "Engine/Core/TextEncoding.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Rendering/Model.h"

std::map<std::string, int> Resources::textures_;
std::map<std::string, std::unique_ptr<Model>> Resources::models_;
std::map<std::string, std::unique_ptr<AnimationClip>> Resources::animationClips_;
std::map<std::string, std::unique_ptr<AudioClip>> Resources::audioClips_;
std::map<std::tuple<std::string, int, int, int>, int> Resources::fonts_;
std::map<std::string, bool> Resources::fontFiles_;
std::map<std::string, std::unique_ptr<Model>> Resources::loadingModels_;
std::vector<Resources::PreloadEntry> Resources::preloads_;
int Resources::preloadTotal_ = 0;
int Resources::preloadDone_ = 0;

namespace
{
	/// <summary>
	/// フォントが見つかったら呼ばれる（EnumFontFamiliesExW の通知。1 つでも来れば「ある」）
	/// </summary>
	/// <param name="logFont">見つかったフォント（使わない）</param>
	/// <param name="textMetric">文字の寸法（使わない）</param>
	/// <param name="fontType">種類（使わない）</param>
	/// <param name="parameter">見つかったかを書き込む先（bool*）</param>
	/// <returns>0（1 つ見つかれば十分なので、探すのをやめる）</returns>
	int CALLBACK OnFontFound(const LOGFONTW* logFont, const TEXTMETRICW* textMetric, DWORD fontType, LPARAM parameter)
	{
		(void)logFont;
		(void)textMetric;
		(void)fontType;
		*reinterpret_cast<bool*>(parameter) = true;
		return 0;
	}
}

int Resources::LoadTexture(const std::string& path)
{
	const auto found = textures_.find(path);
	if (found != textures_.end())
	{
		return found->second;
	}

	// 失敗したものは覚えない（ファイルを直してから読み直せるように）
	const int handle = LoadGraph(TextEncoding::Utf8ToWide(path).c_str());
	if (handle == -1)
	{
		Debug::LogError("画像を読み込めませんでした: " + path);
		return -1;
	}
	textures_[path] = handle;
	return handle;
}

Model* Resources::LoadModel(const std::string& path)
{
	const auto found = models_.find(path);
	if (found != models_.end())
	{
		return found->second.get();
	}
	// 先読みの途中なら、その場で読み終えるまで待って仕上げる
	if (loadingModels_.find(path) != loadingModels_.end())
	{
		return FinishPreloadedModel(path);
	}

	std::unique_ptr<Model> model = std::make_unique<Model>();
	if (!model->Load(path))
	{
		Debug::LogError("モデルを読み込めませんでした: " + path);
		return nullptr;
	}
	Model* result = model.get();
	models_[path] = std::move(model);
	return result;
}

AnimationClip* Resources::LoadAnimationClip(const std::string& path)
{
	const auto found = animationClips_.find(path);
	if (found != animationClips_.end())
	{
		return found->second.get();
	}

	std::unique_ptr<AnimationClip> clip = std::make_unique<AnimationClip>();
	if (!clip->Load(path))
	{
		Debug::LogError("アニメーションを読み込めませんでした: " + path);
		return nullptr;
	}
	AnimationClip* result = clip.get();
	animationClips_[path] = std::move(clip);
	return result;
}

AudioClip* Resources::LoadAudioClip(const std::string& path)
{
	const auto found = audioClips_.find(path);
	if (found != audioClips_.end())
	{
		return found->second.get();
	}

	std::unique_ptr<AudioClip> clip = std::make_unique<AudioClip>();
	if (!clip->Load(path))
	{
		Debug::LogError("音を読み込めませんでした: " + path);
		return nullptr;
	}
	AudioClip* result = clip.get();
	audioClips_[path] = std::move(clip);
	return result;
}

int Resources::GetFont(int size, int thickness, int edgeSize, const std::string& fontName)
{
	const std::string name = fontName.empty() ? DEFAULT_FONT_NAME : fontName;
	const std::tuple<std::string, int, int, int> key(name, size, thickness, edgeSize);
	const auto found = fonts_.find(key);
	if (found != fonts_.end())
	{
		return found->second;
	}

	const int fontType = edgeSize > 0 ? DX_FONTTYPE_ANTIALIASING_EDGE_8X8 : DX_FONTTYPE_ANTIALIASING_8X8;
	const int handle = CreateFontToHandle(TextEncoding::Utf8ToWide(name).c_str(), size, thickness, fontType, -1, edgeSize);
	if (handle == -1)
	{
		Debug::LogError("フォントを作れませんでした（" + name + "・大きさ " + std::to_string(size) + "）");
		return -1;
	}
	fonts_[key] = handle;
	return handle;
}

bool Resources::AddFontFile(const std::string& path)
{
	if (fontFiles_.find(path) != fontFiles_.end())
	{
		return true;
	}
	// FR_PRIVATE：このアプリの中だけで使う（PC のフォントは増えない。アプリを終えると消える）
	const std::wstring fullPath = std::filesystem::absolute(std::filesystem::path(TextEncoding::Utf8ToWide(path))).wstring();
	if (AddFontResourceExW(fullPath.c_str(), FR_PRIVATE, nullptr) == 0)
	{
		Debug::LogError("フォントのファイルを読み込めませんでした: " + path);
		return false;
	}
	fontFiles_[path] = true;
	return true;
}

bool Resources::IsFontAvailable(const std::string& fontName)
{
	LOGFONTW logFont = {};
	logFont.lfCharSet = DEFAULT_CHARSET;
	wcsncpy_s(logFont.lfFaceName, TextEncoding::Utf8ToWide(fontName).c_str(), _TRUNCATE);
	bool isFound = false;
	HDC deviceContext = GetDC(nullptr);
	EnumFontFamiliesExW(deviceContext, &logFont, OnFontFound, reinterpret_cast<LPARAM>(&isFound), 0);
	ReleaseDC(nullptr, deviceContext);
	return isFound;
}

void Resources::PreloadTexture(const std::string& path)
{
	if (textures_.find(path) != textures_.end())
	{
		return;
	}
	SetUseASyncLoadFlag(TRUE);
	const int handle = LoadGraph(TextEncoding::Utf8ToWide(path).c_str());
	SetUseASyncLoadFlag(FALSE);
	if (handle == -1)
	{
		Debug::LogError("画像を読み込めませんでした: " + path);
		return;
	}
	// ハンドルはすぐ使えるようにしておく（読み終える前に使うと、DxLib が読み終えるまで待つ）
	textures_[path] = handle;
	AddPreload(PRELOAD_TYPE::TEXTURE, path, handle);
}

void Resources::PreloadModel(const std::string& path)
{
	if (models_.find(path) != models_.end() || loadingModels_.find(path) != loadingModels_.end())
	{
		return;
	}
	std::unique_ptr<Model> model = std::make_unique<Model>();
	SetUseASyncLoadFlag(TRUE);
	const bool isStarted = model->BeginLoad(path);
	SetUseASyncLoadFlag(FALSE);
	if (!isStarted)
	{
		Debug::LogError("モデルを読み込めませんでした: " + path);
		return;
	}
	const int handle = model->GetHandle();
	loadingModels_[path] = std::move(model);
	AddPreload(PRELOAD_TYPE::MODEL, path, handle);
}

void Resources::PreloadAudioClip(const std::string& path)
{
	if (audioClips_.find(path) != audioClips_.end())
	{
		return;
	}
	std::unique_ptr<AudioClip> clip = std::make_unique<AudioClip>();
	SetUseASyncLoadFlag(TRUE);
	const bool isStarted = clip->Load(path);
	SetUseASyncLoadFlag(FALSE);
	if (!isStarted)
	{
		Debug::LogError("音を読み込めませんでした: " + path);
		return;
	}
	const int handle = clip->GetHandle();
	audioClips_[path] = std::move(clip);
	AddPreload(PRELOAD_TYPE::AUDIO, path, handle);
}

void Resources::UpdatePreload()
{
	for (size_t i = 0; i < preloads_.size();)
	{
		const PreloadEntry& entry = preloads_[i];
		// 先読み中のモデルを LoadModel で先に仕上げていたら、もう調べなくてよい
		const bool isModelFinished = entry.type == PRELOAD_TYPE::MODEL && loadingModels_.find(entry.path) == loadingModels_.end();
		const int state = isModelFinished ? FALSE : CheckHandleASyncLoad(entry.handle);
		if (state == TRUE)
		{
			++i;
			continue;
		}
		if (state == -1)
		{
			Debug::LogError("先読みに失敗しました: " + entry.path);
			DiscardFailedPreload(entry);
		}
		else if (entry.type == PRELOAD_TYPE::MODEL && !isModelFinished)
		{
			FinishPreloadedModel(entry.path);
		}
		++preloadDone_;
		preloads_.erase(preloads_.begin() + static_cast<std::ptrdiff_t>(i));
	}
}

bool Resources::IsPreloading()
{
	return !preloads_.empty();
}

float Resources::GetPreloadProgress()
{
	if (preloadTotal_ <= 0)
	{
		return 1.0f;
	}
	return static_cast<float>(preloadDone_) / static_cast<float>(preloadTotal_);
}

void Resources::AddPreload(PRELOAD_TYPE type, const std::string& path, int handle)
{
	// 前にまとめて頼んだ分が全部終わっていたら、数え直す
	if (preloads_.empty())
	{
		preloadTotal_ = 0;
		preloadDone_ = 0;
	}
	PreloadEntry entry;
	entry.type = type;
	entry.path = path;
	entry.handle = handle;
	preloads_.push_back(entry);
	++preloadTotal_;
}

Model* Resources::FinishPreloadedModel(const std::string& path)
{
	const auto found = loadingModels_.find(path);
	if (found == loadingModels_.end())
	{
		return nullptr;
	}
	std::unique_ptr<Model> model = std::move(found->second);
	loadingModels_.erase(found);
	if (!model->FinishLoad())
	{
		Debug::LogError("モデルを読み込めませんでした: " + path);
		return nullptr;
	}
	Model* result = model.get();
	models_[path] = std::move(model);
	return result;
}

void Resources::DiscardFailedPreload(const PreloadEntry& entry)
{
	switch (entry.type)
	{
	case PRELOAD_TYPE::TEXTURE:
		textures_.erase(entry.path);
		DeleteGraph(entry.handle);
		break;
	case PRELOAD_TYPE::MODEL:
		loadingModels_.erase(entry.path);
		break;
	case PRELOAD_TYPE::AUDIO:
		audioClips_.erase(entry.path);
		break;
	}
}

void Resources::UnloadAll()
{
	preloads_.clear();
	loadingModels_.clear();
	for (const auto& pair : textures_)
	{
		DeleteGraph(pair.second);
	}
	for (const auto& pair : fonts_)
	{
		DeleteFontToHandle(pair.second);
	}
	textures_.clear();
	models_.clear();
	animationClips_.clear();
	audioClips_.clear();
	fonts_.clear();
	for (const auto& pair : fontFiles_)
	{
		const std::wstring fullPath = std::filesystem::absolute(std::filesystem::path(TextEncoding::Utf8ToWide(pair.first))).wstring();
		RemoveFontResourceExW(fullPath.c_str(), FR_PRIVATE, nullptr);
	}
	fontFiles_.clear();
}
