#include "Engine/Scene/Component.h"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include "Engine/Debug/Debug.h"
#include "Engine/Scene/GameObject.h"

namespace
{
	// パラメータファイルを置くフォルダ
	const char* const PARAMETER_DIRECTORY = "Resource/Data/Parameters/";
}

Component::Component()
{
}

Component::~Component()
{
}

void Component::Awake()
{
}

void Component::OnEnable()
{
}

void Component::OnDisable()
{
}

void Component::Start()
{
}

void Component::FixedUpdate()
{
}

void Component::Update()
{
}

void Component::LateUpdate()
{
}

void Component::OnDestroy()
{
}

void Component::OnTriggerEnter(Collider* other)
{
}

void Component::OnTriggerExit(Collider* other)
{
}

void Component::OnDrawGizmos()
{
}

void Component::OnInspectorGUI()
{
}

bool Component::HasParameters() const
{
	return false;
}

void Component::ToJson(nlohmann::json& json) const
{
}

void Component::FromJson(const nlohmann::json& json)
{
}

bool Component::SaveParameters() const
{
	if (!HasParameters())
	{
		return false;
	}

	nlohmann::json json;
	ToJson(json);

	std::error_code error;
	std::filesystem::create_directories(PARAMETER_DIRECTORY, error);
	std::ofstream file(GetParameterFilePath());
	if (!file)
	{
		Debug::LogError("パラメータを保存できませんでした: " + GetParameterFilePath());
		return false;
	}
	file << json.dump(4);
	Debug::Log("パラメータを保存しました: " + GetParameterFilePath());
	return true;
}

bool Component::LoadParameters()
{
	if (!HasParameters())
	{
		return false;
	}

	std::ifstream file(GetParameterFilePath());
	if (!file)
	{
		return false;
	}

	// 壊れたファイルで落ちないように、例外を投げずに読む
	const nlohmann::json json = nlohmann::json::parse(file, nullptr, false);
	if (json.is_discarded())
	{
		Debug::LogWarning("パラメータファイルを読めませんでした: " + GetParameterFilePath());
		return false;
	}
	FromJson(json);
	return true;
}

std::string Component::GetParameterFilePath() const
{
	return std::string(PARAMETER_DIRECTORY) + GetTypeName() + ".json";
}

GameObject* Component::GetGameObject() const
{
	return gameObject_;
}

Transform* Component::GetTransform() const
{
	return gameObject_ != nullptr ? gameObject_->GetTransform() : nullptr;
}

bool Component::IsEnabled() const
{
	return isEnabled_;
}

void Component::SetEnabled(bool isEnabled)
{
	if (isEnabled_ == isEnabled)
	{
		return;
	}
	isEnabled_ = isEnabled;

	if (gameObject_ != nullptr && gameObject_->IsActiveInHierarchy() && !gameObject_->IsDestroyed())
	{
		if (isEnabled_)
		{
			OnEnable();
		}
		else
		{
			OnDisable();
		}
	}
}

bool Component::IsActiveAndEnabled() const
{
	return isEnabled_ && gameObject_ != nullptr && gameObject_->IsActiveInHierarchy();
}

bool Component::HasStarted() const
{
	return hasStarted_;
}
