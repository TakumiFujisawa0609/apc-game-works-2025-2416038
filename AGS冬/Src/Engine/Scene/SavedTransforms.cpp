#include "Engine/Scene/SavedTransforms.h"

#include <filesystem>
#include <fstream>
#include <vector>
#include <nlohmann/json.hpp>
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"

namespace
{
	// 読み込んだ中身（インスペクタが毎フレーム「保存済みか」を調べるので、ファイルは毎回読まずに覚えておく）
	std::string cachedSceneName;
	nlohmann::json cachedEntries = nlohmann::json::array();
	bool isCached = false;

	/// <summary>
	/// 親の直下の GameObject を、並び順のまま集める
	/// </summary>
	/// <param name="scene">シーン</param>
	/// <param name="parent">親（nullptr なら親のない GameObject）</param>
	/// <returns>親の直下の GameObject（破棄予約されたものは除く）</returns>
	std::vector<GameObject*> GetChildrenOf(const Scene& scene, const Transform* parent)
	{
		std::vector<GameObject*> result;
		if (parent != nullptr)
		{
			for (Transform* child : parent->GetChildren())
			{
				GameObject* gameObject = child->GetGameObject();
				if (gameObject != nullptr && !gameObject->IsDestroyed())
				{
					result.push_back(gameObject);
				}
			}
			return result;
		}

		for (const auto& gameObject : scene.GetGameObjects())
		{
			if (!gameObject->IsDestroyed() && gameObject->GetTransform()->GetParent() == nullptr)
			{
				result.push_back(gameObject.get());
			}
		}
		return result;
	}

	/// <summary>
	/// GameObject の道筋を求める（親から順に [名前, 同じ名前の兄弟の中で何番目か] を並べる）
	/// </summary>
	/// <param name="gameObject">GameObject</param>
	/// <returns>道筋</returns>
	nlohmann::json MakePath(const GameObject& gameObject)
	{
		std::vector<const GameObject*> chain;
		for (const GameObject* current = &gameObject; current != nullptr; )
		{
			chain.push_back(current);
			const Transform* parent = current->GetTransform()->GetParent();
			current = parent != nullptr ? parent->GetGameObject() : nullptr;
		}

		nlohmann::json path = nlohmann::json::array();
		for (auto it = chain.rbegin(); it != chain.rend(); ++it)
		{
			const GameObject* current = *it;
			int index = 0;
			for (const GameObject* sibling : GetChildrenOf(*current->GetScene(), current->GetTransform()->GetParent()))
			{
				if (sibling == current)
				{
					break;
				}
				if (sibling->GetName() == current->GetName())
				{
					++index;
				}
			}
			path.push_back(nlohmann::json::array({ current->GetName(), index }));
		}
		return path;
	}

	/// <summary>
	/// 道筋から GameObject を探す
	/// </summary>
	/// <param name="scene">シーン</param>
	/// <param name="path">道筋</param>
	/// <returns>見つかった GameObject（無ければ nullptr）</returns>
	GameObject* FindByPath(const Scene& scene, const nlohmann::json& path)
	{
		if (!path.is_array() || path.empty())
		{
			return nullptr;
		}

		const Transform* parent = nullptr;
		GameObject* found = nullptr;
		for (const nlohmann::json& step : path)
		{
			if (!step.is_array() || step.size() != 2 || !step[0].is_string() || !step[1].is_number_integer())
			{
				return nullptr;
			}
			const std::string name = step[0].get<std::string>();
			int index = step[1].get<int>();

			found = nullptr;
			for (GameObject* candidate : GetChildrenOf(scene, parent))
			{
				if (candidate->GetName() == name && index-- == 0)
				{
					found = candidate;
					break;
				}
			}
			if (found == nullptr)
			{
				return nullptr;
			}
			parent = found->GetTransform();
		}
		return found;
	}

	/// <summary>
	/// 道筋を読みやすい文字列にする（ログ用。"親/子#1" の形）
	/// </summary>
	/// <param name="path">道筋</param>
	/// <returns>読みやすい文字列</returns>
	std::string PathToString(const nlohmann::json& path)
	{
		std::string result;
		for (const nlohmann::json& step : path)
		{
			if (!result.empty())
			{
				result += "/";
			}
			if (step.is_array() && step.size() == 2 && step[0].is_string())
			{
				result += step[0].get<std::string>();
				if (step[1].is_number_integer() && step[1].get<int>() > 0)
				{
					result += "#" + std::to_string(step[1].get<int>());
				}
			}
		}
		return result;
	}

	/// <summary>
	/// 数の配列を読む
	/// </summary>
	/// <param name="json">entry</param>
	/// <param name="key">キー</param>
	/// <param name="count">要素の数</param>
	/// <param name="out">読んだ値を入れる先（count 個）</param>
	/// <returns>読めたら true</returns>
	bool ReadFloats(const nlohmann::json& json, const char* key, size_t count, float* out)
	{
		const auto it = json.find(key);
		if (it == json.end() || !it->is_array() || it->size() != count)
		{
			return false;
		}
		for (size_t i = 0; i < count; ++i)
		{
			if (!(*it)[i].is_number())
			{
				return false;
			}
			out[i] = (*it)[i].get<float>();
		}
		return true;
	}

	/// <summary>
	/// 道筋が同じ項目の番号を探す
	/// </summary>
	/// <param name="path">道筋</param>
	/// <returns>項目の番号（無ければ -1）</returns>
	int FindEntry(const nlohmann::json& path)
	{
		for (size_t i = 0; i < cachedEntries.size(); ++i)
		{
			const nlohmann::json& entry = cachedEntries[i];
			const auto it = entry.find("path");
			if (it != entry.end() && *it == path)
			{
				return static_cast<int>(i);
			}
		}
		return -1;
	}

	/// <summary>
	/// シーンの保存ファイルを読み込んで覚える（覚えているシーンと同じなら何もしない）
	/// </summary>
	/// <param name="scene">シーン</param>
	/// <param name="isForced">同じシーンでも読み直すなら true</param>
	void LoadEntries(const Scene& scene, bool isForced)
	{
		if (isCached && !isForced && cachedSceneName == scene.GetName())
		{
			return;
		}
		isCached = true;
		cachedSceneName = scene.GetName();
		cachedEntries = nlohmann::json::array();

		std::ifstream file(SavedTransforms::GetFilePath(scene));
		if (!file)
		{
			return;
		}
		const nlohmann::json json = nlohmann::json::parse(file, nullptr, false);
		if (json.is_discarded() || !json.is_array())
		{
			Debug::LogWarning("保存した Transform のファイルを読めませんでした: " + SavedTransforms::GetFilePath(scene));
			return;
		}
		cachedEntries = json;
	}

	/// <summary>
	/// 覚えている中身をファイルに書く（空ならファイルを消す）
	/// </summary>
	/// <param name="scene">シーン</param>
	/// <returns>書けたら true</returns>
	bool WriteEntries(const Scene& scene)
	{
		const std::string filePath = SavedTransforms::GetFilePath(scene);
		std::error_code error;
		if (cachedEntries.empty())
		{
			std::filesystem::remove(filePath, error);
			return true;
		}

		std::filesystem::create_directories(std::filesystem::path(filePath).parent_path(), error);
		std::ofstream file(filePath);
		if (!file)
		{
			Debug::LogError("Transform を保存できませんでした: " + filePath);
			return false;
		}
		file << cachedEntries.dump(4);
		return true;
	}
}

void SavedTransforms::Apply(Scene& scene)
{
	LoadEntries(scene, true);

	int appliedCount = 0;
	for (const nlohmann::json& entry : cachedEntries)
	{
		const auto pathIt = entry.find("path");
		if (pathIt == entry.end())
		{
			continue;
		}
		GameObject* gameObject = FindByPath(scene, *pathIt);
		if (gameObject == nullptr)
		{
			Debug::LogWarning("保存した Transform の持ち主が見つかりません（名前か親子関係が変わった？）: " + PathToString(*pathIt));
			continue;
		}

		Transform* transform = gameObject->GetTransform();
		float values[4] = {};
		if (ReadFloats(entry, "position", 3, values))
		{
			transform->SetLocalPosition(Vector3(values[0], values[1], values[2]));
		}
		if (ReadFloats(entry, "rotation", 4, values))
		{
			Quaternion rotation;
			rotation.x = values[0];
			rotation.y = values[1];
			rotation.z = values[2];
			rotation.w = values[3];
			transform->SetLocalRotation(rotation);
		}
		if (ReadFloats(entry, "scale", 3, values))
		{
			transform->SetLocalScale(Vector3(values[0], values[1], values[2]));
		}
		++appliedCount;
	}

	if (appliedCount > 0)
	{
		Debug::Log("保存した Transform を当てました: " + std::to_string(appliedCount) + " 個（" + GetFilePath(scene) + "）");
	}
}

bool SavedTransforms::Save(const GameObject& gameObject)
{
	const Scene& scene = *gameObject.GetScene();
	LoadEntries(scene, false);

	const Transform* transform = gameObject.GetTransform();
	const Vector3 position = transform->GetLocalPosition();
	const Quaternion rotation = transform->GetLocalRotation();
	const Vector3 scale = transform->GetLocalScale();

	nlohmann::json entry;
	entry["path"] = MakePath(gameObject);
	entry["position"] = nlohmann::json::array({ position.x, position.y, position.z });
	entry["rotation"] = nlohmann::json::array({ rotation.x, rotation.y, rotation.z, rotation.w });
	entry["scale"] = nlohmann::json::array({ scale.x, scale.y, scale.z });

	const int index = FindEntry(entry["path"]);
	if (index >= 0)
	{
		cachedEntries[static_cast<size_t>(index)] = entry;
	}
	else
	{
		cachedEntries.push_back(entry);
	}

	if (!WriteEntries(scene))
	{
		return false;
	}
	Debug::Log("Transform を保存しました: " + PathToString(entry["path"]));
	return true;
}

bool SavedTransforms::Remove(const GameObject& gameObject)
{
	const Scene& scene = *gameObject.GetScene();
	LoadEntries(scene, false);

	const nlohmann::json path = MakePath(gameObject);
	const int index = FindEntry(path);
	if (index < 0)
	{
		return true;
	}
	cachedEntries.erase(cachedEntries.begin() + index);

	if (!WriteEntries(scene))
	{
		return false;
	}
	Debug::Log("Transform の保存を消しました（次からはコードの値に戻る）: " + PathToString(path));
	return true;
}

bool SavedTransforms::IsSaved(const GameObject& gameObject)
{
	LoadEntries(*gameObject.GetScene(), false);
	return FindEntry(MakePath(gameObject)) >= 0;
}

std::string SavedTransforms::GetFilePath(const Scene& scene)
{
	return std::string(DIRECTORY) + scene.GetName() + ".json";
}
