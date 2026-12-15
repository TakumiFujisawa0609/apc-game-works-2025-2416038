#include "Engine/Scene/GameObject.h"

#include "Engine/Scene/Transform.h"

GameObject::GameObject(const std::string& name, Scene* scene)
	: name_(name), scene_(scene)
{
	// Transform は必ず最初に付ける
	transform_ = AddComponent<Transform>();
}

GameObject::~GameObject()
{
}

const std::vector<std::unique_ptr<Component>>& GameObject::GetComponents() const
{
	return components_;
}

Transform* GameObject::GetTransform() const
{
	return transform_;
}

Scene* GameObject::GetScene() const
{
	return scene_;
}

const std::string& GameObject::GetName() const
{
	return name_;
}

void GameObject::SetName(const std::string& name)
{
	name_ = name;
}

const std::string& GameObject::GetTag() const
{
	return tag_;
}

void GameObject::SetTag(const std::string& tag)
{
	tag_ = tag;
}

bool GameObject::CompareTag(const std::string& tag) const
{
	return tag_ == tag;
}

int GameObject::GetLayer() const
{
	return layer_;
}

void GameObject::SetLayer(int layer)
{
	if (layer >= 0 && layer < 32)
	{
		layer_ = layer;
	}
}

bool GameObject::IsActiveSelf() const
{
	return isActive_;
}

bool GameObject::IsActiveInHierarchy() const
{
	if (!isActive_)
	{
		return false;
	}
	const Transform* parent = transform_ != nullptr ? transform_->GetParent() : nullptr;
	return parent == nullptr || parent->GetGameObject()->IsActiveInHierarchy();
}

void GameObject::SetActive(bool isActive)
{
	if (isActive_ == isActive)
	{
		return;
	}
	const bool wasActive = IsActiveInHierarchy();
	isActive_ = isActive;
	const bool nowActive = IsActiveInHierarchy();
	if (wasActive != nowActive && !isDestroyed_)
	{
		NotifyActiveChanged(nowActive);
	}
}

bool GameObject::IsDestroyed() const
{
	return isDestroyed_;
}

void GameObject::SendTriggerEnter(Collider* other)
{
	for (size_t i = 0; i < components_.size(); ++i)
	{
		Component* component = components_[i].get();
		if (component->IsEnabled())
		{
			component->OnTriggerEnter(other);
		}
	}
}

void GameObject::SendTriggerExit(Collider* other)
{
	for (size_t i = 0; i < components_.size(); ++i)
	{
		Component* component = components_[i].get();
		if (component->IsEnabled())
		{
			component->OnTriggerExit(other);
		}
	}
}

void GameObject::InitializeComponent(Component* component)
{
	component->gameObject_ = this;
	component->Awake();
	if (component->IsEnabled() && IsActiveInHierarchy())
	{
		component->OnEnable();
	}
}

void GameObject::NotifyActiveChanged(bool isActive)
{
	for (size_t i = 0; i < components_.size(); ++i)
	{
		Component* component = components_[i].get();
		if (!component->IsEnabled())
		{
			continue;
		}
		if (isActive)
		{
			component->OnEnable();
		}
		else
		{
			component->OnDisable();
		}
	}

	// 子は自分自身がアクティブなものだけ状態が変わる
	for (Transform* child : transform_->GetChildren())
	{
		GameObject* childObject = child->GetGameObject();
		if (childObject->IsActiveSelf())
		{
			childObject->NotifyActiveChanged(isActive);
		}
	}
}

void GameObject::CallDestroyCallbacks()
{
	// 2 回目以降は何もしない
	if (isDestroyCallbackCalled_)
	{
		return;
	}
	isDestroyCallbackCalled_ = true;

	const bool isActive = IsActiveInHierarchy();
	for (size_t i = 0; i < components_.size(); ++i)
	{
		Component* component = components_[i].get();
		if (isActive && component->IsEnabled())
		{
			component->OnDisable();
		}
		component->OnDestroy();
	}
}
