#pragma once

#include "Engine/Scene/Scene.h"

class MeshRenderer;

// タイトルのシーン（旧版の見た目をそのまま作り直したもの）
// 暗いスタジオの木の床にレトロなテレビが置いてあり（画面に 9STEP のロゴ）、
// その前を主人公のネズミが大きな姿でぐるぐる走り回る。メニューは画面の右に英字で並ぶ。
// 旧版は cm 単位で作られていたので、位置は旧版の値を 100 で割って m にしている。
class TitleScene : public Scene
{
public:
	// シーン名（SceneManager への登録と切り替えに使う）
	static constexpr const char* NAME = "Title";

	/// <summary>
	/// 作る
	/// </summary>
	TitleScene();

	/// <summary>
	/// 重いファイル（モデル・画像・音）の読み込みを頼む（ロード画面の間に裏で読み込む）
	/// </summary>
	void OnPreload() override;

	/// <summary>
	/// シーンを組み立てる
	/// </summary>
	void OnLoad() override;

private:
	// テレビと床のモデル（旧版と同じ）
	static constexpr const char* TV_MODEL_PATH = "Resource/Model/Stage/TV.mv1";
	static constexpr const char* FLOOR_MODEL_PATH = "Resource/Model/Stage/floor.mv1";

	// 旧版のモデルは cm 単位なので、m に直す拡大率
	static constexpr float CENTIMETER_TO_METER = 0.01f;

	// 主人公の大きさ（旧版はモデルを 2.5 倍にしていた）
	static constexpr float PLAYER_SCALE = 2.5f;

	// 主人公の走る速さ（m/秒。旧版は 1 フレームに 5cm × 60 フレーム）
	static constexpr float PLAYER_RUN_SPEED = 3.0f;

	// カメラの画角（度。DxLib の既定と同じ 60 度）
	static constexpr float CAMERA_FIELD_OF_VIEW = 60.0f;

	// テレビの画面のマテリアルの名前（モデルの中の名前）と、画面の自己発光の強さ
	static constexpr const char* TV_SCREEN_MATERIAL_NAME = "Space_Key";
	static constexpr float TV_SCREEN_EMISSION = 0.85f;

	// 床の自己発光の強さ（旧版のマテリアルの設定 emi 0.4）
	static constexpr float FLOOR_EMISSION = 0.4f;

	// 点光源（旧版：届く距離 1000cm、弱まり方 (0, 0.001, 0)。距離を m にすると 1 次の係数は 0.1）
	// 届く距離は、テレビの奥まで当たるよう旧版より少し広くしている
	static constexpr float POINT_LIGHT_RANGE = 13.0f;
	static constexpr float POINT_LIGHT_ATTENUATION = 0.1f;
	static constexpr float POINT_LIGHT_INTENSITY = 1.0f;

	// 点光源のシェーダー
	static constexpr const char* POINT_LIT_SHADER_NAME = "PointLit";

	// 主人公の見た目のシェーダー（旧版は全部のマテリアルを自己発光にして、明るく見せていた）
	static constexpr const char* PLAYER_SHADER_NAME = "Unlit";

	/// <summary>
	/// テレビ・床など、置いておくだけのモデルを作る
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="modelPath">モデルのパス</param>
	/// <param name="emission">自己発光の強さ</param>
	/// <returns>MeshRenderer</returns>
	MeshRenderer* CreateProp(const char* name, const char* modelPath, float emission);

	/// <summary>
	/// テレビの画面だけを光らせる
	/// </summary>
	/// <param name="tv">テレビの MeshRenderer</param>
	void SetScreenGlow(MeshRenderer* tv);

	/// <summary>
	/// 走り回る主人公を作る
	/// </summary>
	/// <param name="groundHeight">床の上面の高さ（m）</param>
	void CreateRunner(float groundHeight);
};
