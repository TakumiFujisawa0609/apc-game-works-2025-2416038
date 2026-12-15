#include "Engine/Scene/Scene.h"

#include <algorithm>
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/RenderView.h"
#include "Engine/Rendering/RenderWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/UIElement.h"

Scene::Scene(const std::string& name)
	: name_(name)
	, physicsWorld_(std::make_unique<PhysicsWorld>())
	, renderWorld_(std::make_unique<RenderWorld>())
{
}

Scene::~Scene()
{
	DestroyAll();
}

void Scene::OnPreload()
{
	// 何も頼まないシーンは、OnLoad の中でその場で読み込む
}

GameObject* Scene::CreateGameObject(const std::string& name)
{
	gameObjects_.push_back(std::make_unique<GameObject>(name, this));
	return gameObjects_.back().get();
}

void Scene::Destroy(GameObject* gameObject)
{
	if (gameObject == nullptr || gameObject->IsDestroyed())
	{
		return;
	}
	MarkDestroyed(gameObject);
	hasPendingDestroy_ = true;
}

GameObject* Scene::Find(const std::string& name) const
{
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_)
	{
		if (!gameObject->IsDestroyed() && gameObject->GetName() == name)
		{
			return gameObject.get();
		}
	}
	return nullptr;
}

const std::vector<std::unique_ptr<GameObject>>& Scene::GetGameObjects() const
{
	return gameObjects_;
}

bool Scene::Contains(const GameObject* gameObject) const
{
	for (const std::unique_ptr<GameObject>& item : gameObjects_)
	{
		if (item.get() == gameObject)
		{
			return !item->IsDestroyed();
		}
	}
	return false;
}

const std::string& Scene::GetName() const
{
	return name_;
}

PhysicsWorld& Scene::GetPhysicsWorld() const
{
	return *physicsWorld_;
}

RenderWorld& Scene::GetRenderWorld() const
{
	return *renderWorld_;
}

void Scene::FixedUpdate()
{
	CallStart();
	// ループ中に GameObject やコンポーネントが増えてもよいように添字で回す
	for (size_t i = 0; i < gameObjects_.size(); ++i)
	{
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		const auto& components = gameObject->GetComponents();
		for (size_t j = 0; j < components.size(); ++j)
		{
			Component* component = components[j].get();
			if (component->IsEnabled() && component->HasStarted())
			{
				component->FixedUpdate();
			}
		}
	}
}

void Scene::Update()
{
	CallStart();
	for (size_t i = 0; i < gameObjects_.size(); ++i)
	{
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		const auto& components = gameObject->GetComponents();
		for (size_t j = 0; j < components.size(); ++j)
		{
			Component* component = components[j].get();
			if (component->IsEnabled() && component->HasStarted())
			{
				component->Update();
			}
		}
	}
}

void Scene::LateUpdate()
{
	CallStart();
	for (size_t i = 0; i < gameObjects_.size(); ++i)
	{
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		const auto& components = gameObject->GetComponents();
		for (size_t j = 0; j < components.size(); ++j)
		{
			Component* component = components[j].get();
			if (component->IsEnabled() && component->HasStarted())
			{
				component->LateUpdate();
			}
		}
	}
}

void Scene::Render()
{
	Camera* camera = Camera::GetMain();
	if (camera != nullptr)
	{
		camera->Apply();
	}
	// カメラの行列とライトをシェーダーに渡す
	Graphics::SetupFrame();

	// カリング → 並べ替え → 描画は RenderWorld に任せる
	if (camera != nullptr)
	{
		renderWorld_->Render(camera->CreateRenderView());
	}
}

void Scene::RenderUI()
{
	// UI を集めて、描く順番（sortingOrder）の小さい順に並べる。同じ順番なら作った順
	std::vector<UIElement*> elements;
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_)
	{
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		for (const std::unique_ptr<Component>& component : gameObject->GetComponents())
		{
			UIElement* element = dynamic_cast<UIElement*>(component.get());
			if (element != nullptr && element->IsEnabled())
			{
				elements.push_back(element);
			}
		}
	}
	std::stable_sort(elements.begin(), elements.end(), [](const UIElement* a, const UIElement* b)
	{
		return a->GetSortingOrder() < b->GetSortingOrder();
	});

	for (UIElement* element : elements)
	{
		element->RenderUI();
	}
}

void Scene::DrawGizmos()
{
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_)
	{
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		for (const std::unique_ptr<Component>& component : gameObject->GetComponents())
		{
			if (component->IsEnabled())
			{
				component->OnDrawGizmos();
			}
		}
	}
}

void Scene::ProcessDestroy()
{
	if (!hasPendingDestroy_)
	{
		return;
	}
	hasPendingDestroy_ = false;

	// 1. コールバック（OnDisable → OnDestroy）。この中で Destroy が増えることもあるので、増えなくなるまで回す
	bool hasCalled = true;
	while (hasCalled)
	{
		hasCalled = false;
		for (size_t i = 0; i < gameObjects_.size(); ++i)
		{
			GameObject* gameObject = gameObjects_[i].get();
			if (gameObject->IsDestroyed() && !gameObject->isDestroyCallbackCalled_)
			{
				gameObject->CallDestroyCallbacks();
				hasCalled = true;
			}
		}
	}

	// 2. 消す前に親子関係を全部切る（消した後の親を触らないように）
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_)
	{
		if (gameObject->IsDestroyed())
		{
			gameObject->GetTransform()->DetachFromHierarchy();
		}
	}

	// 3. 実際に消す
	gameObjects_.erase(
		std::remove_if(gameObjects_.begin(), gameObjects_.end(), [](const std::unique_ptr<GameObject>& gameObject)
		{
			return gameObject->IsDestroyed();
		}),
		gameObjects_.end());
}

void Scene::DestroyAll()
{
	for (size_t i = 0; i < gameObjects_.size(); ++i)
	{
		GameObject* gameObject = gameObjects_[i].get();
		gameObject->isDestroyed_ = true;
		gameObject->CallDestroyCallbacks();
	}
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_)
	{
		gameObject->GetTransform()->DetachFromHierarchy();
	}
	gameObjects_.clear();
	hasPendingDestroy_ = false;
}

void Scene::CallStart()
{
	for (size_t i = 0; i < gameObjects_.size(); ++i)
	{
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsDestroyed() || !gameObject->IsActiveInHierarchy())
		{
			continue;
		}
		const auto& components = gameObject->GetComponents();
		for (size_t j = 0; j < components.size(); ++j)
		{
			Component* component = components[j].get();
			if (component->IsEnabled() && !component->hasStarted_)
			{
				component->hasStarted_ = true;
				component->Start();
			}
		}
	}
}

void Scene::MarkDestroyed(GameObject* gameObject)
{
	gameObject->isDestroyed_ = true;
	for (Transform* child : gameObject->GetTransform()->GetChildren())
	{
		MarkDestroyed(child->GetGameObject());
	}
}
