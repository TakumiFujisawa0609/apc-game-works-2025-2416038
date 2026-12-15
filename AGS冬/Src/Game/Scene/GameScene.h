#pragma once

#include "Engine/Scene/Scene.h"

class GameObject;
class PanelGrid;
class Transform;
class UIMenu;

// ゲーム本編のシーン（3×3 の液晶パネルの上で、4 分間ギミックをよけきる）
class GameScene : public Scene
{
public:
	// シーン名（SceneManager への登録と切り替えに使う）
	static constexpr const char* NAME = "Game";

	/// <summary>
	/// 作る
	/// </summary>
	GameScene();

	/// <summary>
	/// 重いファイル（モデル・画像・音）の読み込みを頼む（ロード画面の間に裏で読み込む）
	/// </summary>
	void OnPreload() override;

	/// <summary>
	/// シーンを組み立てる
	/// </summary>
	void OnLoad() override;

private:
	// 背景の色（スタジオの暗がり。パネルの光が引き立つように暗くする）
	static constexpr float STUDIO_COLOR_RED = 0.015f;
	static constexpr float STUDIO_COLOR_GREEN = 0.02f;
	static constexpr float STUDIO_COLOR_BLUE = 0.05f;

	// 番組のテレビ（床の奥の上の方に置き、画面を少し下へ向ける。3 人称のカメラから見上げる形になるので）
	// インスペクタで Transform を保存したときは、そちらが優先される（Resource/Data/Transforms/<シーン名>.json）
	static constexpr float TV_SCREEN_BOTTOM_Y = -1.2f;	// 画面の下のふちの高さ（m。床の面が 0）
	static constexpr float TV_SCREEN_BOTTOM_Z = 16.5f;	// 画面の下のふちの奥行き（m）
	static constexpr float TV_SCALE = 0.009f;			// テレビの大きさ（モデルは cm）
	static constexpr float TV_TILT = -8.0f;				// 倒す角度（度。+ で後ろへ倒して画面を上へ、- で前へ倒して画面を下へ向ける）

	// プレイヤーの当たり判定（m）

	static constexpr float PLAYER_RADIUS = 0.35f;
	static constexpr float PLAYER_HEIGHT = 1.2f;

	// 色収差のポストエフェクトのシェーダー
	static constexpr const char* CHROMATIC_ABERRATION_SHADER_NAME = "ChromaticAberration";

	/// <summary>
	/// プレイヤーを作る
	/// </summary>
	/// <param name="grid">床</param>
	/// <returns>プレイヤー</returns>
	GameObject* CreatePlayer(PanelGrid* grid);

	/// <summary>
	/// 結果のメニュー（もう一度・タイトルへ）を作る。最初は閉じている
	/// </summary>
	/// <param name="parent">親</param>
	/// <returns>メニュー</returns>
	UIMenu* CreateResultMenu(Transform* parent);
};
