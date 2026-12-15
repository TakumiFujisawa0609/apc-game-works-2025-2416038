#pragma once

#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "Engine/Scene/Component.h"

class Scene;
class Transform;
class Collider;

// シーンに置かれる物体（Unity の GameObject 相当）
// Scene::CreateGameObject() で作成。作った時点で Transform が付いている。
class GameObject
{
public:
	/// <summary>
	/// ゲームをオブジェクトを作成
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="scene">所属するシーン</param>
	GameObject(const std::string& name, Scene* scene);
	~GameObject();

	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	/// <summary>
	/// コンポーネントを付ける（Awake → OnEnable がすぐ呼ばれる）
	/// </summary>
	/// <param name="args">コンポーネントのコンストラクタ引数</param>
	/// <returns>付けたコンポーネント</returns>
	template<class T, class... Args>
	T* AddComponent(Args&&... args);

	/// <summary>
	/// コンポーネントを探す（無ければ nullptr）
	/// </summary>
	/// <returns>見つかったコンポーネント（無ければ nullptr）</returns>
	template<class T>
	T* GetComponent() const;

	/// <summary>
	/// 付いているコンポーネントの一覧
	/// </summary>
	/// <returns>付いているコンポーネントの一覧</returns>
	const std::vector<std::unique_ptr<Component>>& GetComponents() const;

	/// <summary>
	/// Transform を返す
	/// </summary>
	/// <returns>Transform</returns>
	Transform* GetTransform() const;

	/// <summary>
	/// 所属するシーン
	/// </summary>
	/// <returns>所属するシーン</returns>
	Scene* GetScene() const;

	/// <summary>
	/// 名前
	/// </summary>
	/// <returns>名前</returns>
	const std::string& GetName() const;

	/// <summary>
	/// 名前を設定する
	/// </summary>
	/// <param name="name">名前</param>
	void SetName(const std::string& name);

	/// <summary>
	/// タグ
	/// </summary>
	/// <returns>タグ</returns>
	const std::string& GetTag() const;

	/// <summary>
	/// タグを設定する
	/// </summary>
	/// <param name="tag">タグ</param>
	void SetTag(const std::string& tag);

	/// <summary>
	/// タグが一致するか
	/// </summary>
	/// <param name="tag">比べるタグ</param>
	/// <returns>タグが一致するなら true</returns>
	bool CompareTag(const std::string& tag) const;

	/// <summary>
	/// レイヤー番号（0〜31）
	/// </summary>
	/// <returns>レイヤー番号（0〜31）</returns>
	int GetLayer() const;

	/// <summary>
	/// レイヤー番号を設定する
	/// </summary>
	/// <param name="layer">レイヤー番号（0〜31）</param>
	void SetLayer(int layer);

	/// <summary>
	/// 自分自身のアクティブフラグ
	/// </summary>
	/// <returns>アクティブなら true（親のアクティブは見ない）</returns>
	bool IsActiveSelf() const;

	/// <summary>
	/// 親も含めてアクティブか
	/// </summary>
	/// <returns>親も含めてアクティブなら true</returns>
	bool IsActiveInHierarchy() const;

	/// <summary>
	/// アクティブを切り替える（子にも OnEnable / OnDisable が伝わる）
	/// </summary>
	/// <param name="isActive">アクティブにするか</param>
	void SetActive(bool isActive);

	/// <summary>
	/// 破棄予約されているか
	/// </summary>
	/// <returns>破棄予約されているなら true</returns>
	bool IsDestroyed() const;

	/// <summary>
	/// 全コンポーネントに OnTriggerEnter を送る
	/// </summary>
	/// <param name="other">相手のコライダ</param>
	void SendTriggerEnter(Collider* other);

	/// <summary>
	/// 全コンポーネントに OnTriggerExit を送る
	/// </summary>
	/// <param name="other">相手のコライダ</param>
	void SendTriggerExit(Collider* other);

private:
	friend class Scene;

	/// <summary>
	/// 付けたばかりのコンポーネントを初期化する（Awake → OnEnable）
	/// </summary>
	/// <param name="component">付けたコンポーネント</param>
	void InitializeComponent(Component* component);

	/// <summary>
	/// アクティブ状態が変わったことを自分と子に伝える
	/// </summary>
	/// <param name="isActive">新しい状態</param>
	void NotifyActiveChanged(bool isActive);

	/// <summary>
	/// 破棄の前処理（OnDisable → OnDestroy）
	/// </summary>
	void CallDestroyCallbacks();

	std::string name_;
	std::string tag_ = "Untagged";
	int layer_ = 0;
	bool isActive_ = true;
	bool isDestroyed_ = false;
	bool isDestroyCallbackCalled_ = false;
	Scene* scene_ = nullptr;
	Transform* transform_ = nullptr;
	std::vector<std::unique_ptr<Component>> components_;
};

// ============================================================
// テンプレートの実装（テンプレートはヘッダーに書く必要がある）
// ============================================================

template<class T, class... Args>
T* GameObject::AddComponent(Args&&... args)
{
	static_assert(std::is_base_of_v<Component, T>, "T は Component を継承している必要があります");
	std::unique_ptr<T> component = std::make_unique<T>(std::forward<Args>(args)...);
	T* result = component.get();
	components_.push_back(std::move(component));
	InitializeComponent(result);
	return result;
}

template<class T>
T* GameObject::GetComponent() const
{
	for (const std::unique_ptr<Component>& component : components_)
	{
		if (T* result = dynamic_cast<T*>(component.get()))
		{
			return result;
		}
	}
	return nullptr;
}

template<class T>
T* Component::GetComponent() const
{
	return gameObject_ != nullptr ? gameObject_->GetComponent<T>() : nullptr;
}
