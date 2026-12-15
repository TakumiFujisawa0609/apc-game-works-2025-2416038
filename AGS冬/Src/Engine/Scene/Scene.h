#pragma once

#include <memory>
#include <string>
#include <vector>

class GameObject;
class PhysicsWorld;
class RenderWorld;

// シーン（Unity の Scene 相当）
// 継承して OnLoad() で GameObject を作る。
class Scene
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="name">シーン名</param>
	explicit Scene(const std::string& name);
	virtual ~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	/// <summary>
	/// 重いファイルの読み込みを頼む（OnLoad の前に 1 回呼ばれる）
	/// ここで Resources::PreloadModel などを呼んでおくと、ロード画面の間に裏で読み込み、
	/// 全部読み終えてから OnLoad が呼ばれる（OnLoad で同じファイルを読んでも待たない）。
	/// 頼まなかったファイルは、今までどおり OnLoad の中でその場で読み込む。
	/// </summary>
	virtual void OnPreload();

	/// <summary>
	/// シーンを組み立てる（読み込み時に 1 回呼ばれる）
	/// </summary>
	virtual void OnLoad() = 0;

	/// <summary>
	/// GameObject を作る
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>GameObject</returns>
	GameObject* CreateGameObject(const std::string& name);

	/// <summary>
	/// GameObject を破棄する（子も含む。実際に消えるのはフレームの最後）
	/// </summary>
	/// <param name="gameObject">破棄する GameObject</param>
	void Destroy(GameObject* gameObject);

	/// <summary>
	/// 名前で探す（最初に見つかったもの。無ければ nullptr）
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>最初に見つかった GameObject（無ければ nullptr）</returns>
	GameObject* Find(const std::string& name) const;

	/// <summary>
	/// 全 GameObject
	/// </summary>
	/// <returns>全 GameObject</returns>
	const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const;

	/// <summary>
	/// GameObject が存在しているか（破棄予約されたものは false）
	/// </summary>
	/// <param name="gameObject">調べる GameObject</param>
	/// <returns>GameObject が存在しているなら true</returns>
	bool Contains(const GameObject* gameObject) const;

	/// <summary>
	/// シーン名
	/// </summary>
	/// <returns>シーン名</returns>
	const std::string& GetName() const;

	/// <summary>
	/// このシーンの物理の世界（コライダの登録先）
	/// </summary>
	/// <returns>物理の世界</returns>
	PhysicsWorld& GetPhysicsWorld() const;

	/// <summary>
	/// このシーンの描画の世界（Renderer の登録先）
	/// </summary>
	/// <returns>描画の世界</returns>
	RenderWorld& GetRenderWorld() const;

	// ---- Application / SceneManager から呼ぶ ----

	/// <summary>
	/// 全コンポーネントの FixedUpdate を呼ぶ
	/// </summary>
	void FixedUpdate();

	/// <summary>
	/// 全コンポーネントの Update を呼ぶ
	/// </summary>
	void Update();

	/// <summary>
	/// 全コンポーネントの LateUpdate を呼ぶ
	/// </summary>
	void LateUpdate();

	/// <summary>
	/// カメラとライトを適用して Renderer を描く
	/// </summary>
	void Render();

	/// <summary>
	/// UI（UIElement）を描く順番の小さい順に描く（3D とポストエフェクトの後に呼ぶ）
	/// </summary>
	void RenderUI();

	/// <summary>
	/// 全コンポーネントの OnDrawGizmos を呼ぶ
	/// </summary>
	void DrawGizmos();

	/// <summary>
	/// 破棄予約された GameObject を実際に消す
	/// </summary>
	void ProcessDestroy();

	/// <summary>
	/// 全 GameObject を破棄する（シーンを閉じるとき）
	/// </summary>
	void DestroyAll();

private:
	/// <summary>
	/// まだ Start していないコンポーネントの Start を呼ぶ
	/// </summary>
	void CallStart();

	/// <summary>
	/// 破棄予約の印を子にも付ける
	/// </summary>
	/// <param name="gameObject">印を付ける GameObject</param>
	void MarkDestroyed(GameObject* gameObject);

	std::string name_;

	// 物理と描画の世界はシーンが持つ（シーンを切り替えると、登録も一緒に消える）。
	// GameObject より先に宣言し、GameObject（コライダなど）が先に消えるようにする
	std::unique_ptr<PhysicsWorld> physicsWorld_;
	std::unique_ptr<RenderWorld> renderWorld_;
	std::vector<std::unique_ptr<GameObject>> gameObjects_;
	bool hasPendingDestroy_ = false;
};
