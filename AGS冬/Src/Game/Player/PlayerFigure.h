#pragma once

class GameObject;
class MeshRenderer;
class Scene;

// 主人公（ネズミ）の見た目を作る（ゲームとタイトルで同じものを使う）
// 見た目は子の GameObject に分け、親には PlayerAnimation を付ける
// （モデルの向き・大きさの調整が、当たり判定や操作の向きに影響しないように）。
class PlayerFigure
{
public:
	// モデルと画像
	static constexpr const char* MODEL_PATH = "Resource/Model/Player/Mouse.mv1";
	static constexpr const char* TEXTURE_PATH = "Resource/Model/Player/Mouse.fbm/Ch14_1001_Diffuse.png";

	// モデルの向きの補正（度）
	static constexpr float MODEL_YAW = 180.0f;

	// ゲーム中の高さ（m）
	static constexpr float DEFAULT_HEIGHT = 1.3f;

	/// <summary>
	/// 見た目を作って owner の子にし、owner に PlayerAnimation を付ける
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="owner">付ける相手</param>
	/// <param name="height">モデルの高さ（m）。モデルの大きさから拡大率を決める（モデルの単位が cm か m かを気にしなくてよいように）</param>
	/// <returns>見た目の MeshRenderer</returns>
	static MeshRenderer* Create(Scene& scene, GameObject* owner, float height = DEFAULT_HEIGHT);

	/// <summary>
	/// モデルと画像を先読みする（シーンの OnPreload で呼ぶ）
	/// </summary>
	static void Preload();
};
