#pragma once

#include <string>
#include <nlohmann/json_fwd.hpp>

class GameObject;
class Transform;
class Collider;

// コンポーネントの基底クラス（Unity の MonoBehaviour 相当）
// GameObject::AddComponent<T>() で付ける。直接 new しない。
class Component
{
public:
	Component();
	virtual ~Component();

	Component(const Component&) = delete;
	Component& operator=(const Component&) = delete;

	// ---- ライフサイクル（必要なものだけ override する） ----

	/// <summary>
	/// AddComponent の直後に 1 回呼ばれる
	/// </summary>
	virtual void Awake();

	/// <summary>
	/// 有効になったときに呼ばれる
	/// </summary>
	virtual void OnEnable();

	/// <summary>
	/// 無効になったときに呼ばれる
	/// </summary>
	virtual void OnDisable();

	/// <summary>
	/// 最初の Update の直前に 1 回呼ばれる
	/// </summary>
	virtual void Start();

	/// <summary>
	/// 固定間隔で呼ばれる
	/// </summary>
	virtual void FixedUpdate();

	/// <summary>
	/// 毎フレーム呼ばれる
	/// </summary>
	virtual void Update();

	/// <summary>
	/// 全員の Update の後に呼ばれる
	/// </summary>
	virtual void LateUpdate();

	/// <summary>
	/// 破棄されるときに呼ばれる
	/// </summary>
	virtual void OnDestroy();

	/// <summary>
	/// トリガーに入ったときに呼ばれる
	/// </summary>
	/// <param name="other">相手のコライダ</param>
	virtual void OnTriggerEnter(Collider* other);

	/// <summary>
	/// トリガーから出たときに呼ばれる
	/// </summary>
	/// <param name="other">相手のコライダ</param>
	virtual void OnTriggerExit(Collider* other);

	// ---- デバッグ（USE_DEBUG_TOOLS が有効なときだけ呼ばれる） ----

	/// <summary>
	/// Gizmos でデバッグ用の形を描く
	/// </summary>
	virtual void OnDrawGizmos();

	/// <summary>
	/// インスペクタに表示する中身を ImGui で書く
	/// </summary>
	virtual void OnInspectorGUI();

	// ---- 型情報・パラメータの保存 ----

	/// <summary>
	/// 型名（インスペクタの見出しと保存ファイル名に使う）
	/// </summary>
	/// <returns>型名（インスペクタの見出しと保存ファイル名に使う）</returns>
	virtual const char* GetTypeName() const = 0;

	/// <summary>
	/// 保存できるパラメータを持っているか（true なら ToJson / FromJson を実装する）
	/// </summary>
	/// <returns>保存できるパラメータを持っているなら true</returns>
	virtual bool HasParameters() const;

	/// <summary>
	/// パラメータを JSON に書き出す
	/// </summary>
	/// <param name="json">書き出し先</param>
	virtual void ToJson(nlohmann::json& json) const;

	/// <summary>
	/// パラメータを JSON から読み込む（無い項目は今の値のまま）
	/// </summary>
	/// <param name="json">読み込み元</param>
	virtual void FromJson(const nlohmann::json& json);

	/// <summary>
	/// パラメータを Resource/Data/Parameters/<型名>.json に保存する
	/// </summary>
	/// <returns>成功したか</returns>
	bool SaveParameters() const;

	/// <summary>
	/// パラメータを Resource/Data/Parameters/<型名>.json から読み込む
	/// </summary>
	/// <returns>成功したか（ファイルが無ければ false）</returns>
	bool LoadParameters();

	/// <summary>
	/// パラメータの保存先のパス
	/// </summary>
	/// <returns>パラメータの保存先のパス</returns>
	std::string GetParameterFilePath() const;

	// ---- 取得・設定 ----

	/// <summary>
	/// 付いている GameObject
	/// </summary>
	/// <returns>付いている GameObject</returns>
	GameObject* GetGameObject() const;

	/// <summary>
	/// 付いている GameObject の Transform
	/// </summary>
	/// <returns>付いている GameObject の Transform</returns>
	Transform* GetTransform() const;

	/// <summary>
	/// 有効か（自分自身のフラグ）
	/// </summary>
	/// <returns>有効なら true</returns>
	bool IsEnabled() const;

	/// <summary>
	/// 有効 / 無効を切り替える
	/// </summary>
	/// <param name="isEnabled">有効にするか</param>
	void SetEnabled(bool isEnabled);

	/// <summary>
	/// 自分が有効で、GameObject もアクティブか
	/// </summary>
	/// <returns>自分が有効で、GameObject もアクティブなら true</returns>
	bool IsActiveAndEnabled() const;

	/// <summary>
	/// Start が呼ばれ済みか
	/// </summary>
	/// <returns>Start が呼ばれ済みなら true</returns>
	bool HasStarted() const;

	/// <summary>
	/// 同じ GameObject に付いているコンポーネントを探す
	/// </summary>
	/// <returns>見つかったもの（無ければ nullptr）</returns>
	template<class T>
	T* GetComponent() const;

private:
	friend class GameObject;
	friend class Scene;

	GameObject* gameObject_ = nullptr;
	bool isEnabled_ = true;
	bool hasStarted_ = false;
};

// テンプレートの実装は GameObject.h の末尾にある
#include "Engine/Scene/GameObject.h"
