#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class Material;
class MeshRenderer;
class Scene;

// 床の奥に置く、ブラウン管テレビ（番組のテレビ。クイズのお題などを映す）
// テレビのモデル（TV.mv1。タイトルと同じ）の画面のマテリアルだけを TvScreen シェーダーに替え、画像を映す。
// 映すものを替えるときは、砂嵐をはさんで「チャンネルが変わった」ように見せる。
class TvScreen : public Component
{
public:
	// テレビのモデルと、画面のマテリアルの名前
	static constexpr const char* MODEL_PATH = "Resource/Model/Stage/TV.mv1";
	static constexpr const char* SCREEN_MATERIAL_NAME = "Space_Key";

	// 画面のシェーダー（Src/Game/Shader/TvScreenPS.hlsl）
	static constexpr const char* SHADER_NAME = "TvScreen";

	/// <summary>
	/// テレビを作る
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="layer">レイヤー</param>
	/// <param name="screenBottom">画面の下のふちの中心の位置</param>
	/// <param name="scale">モデルの大きさ（モデルは cm なので 0.01 で実物大）</param>
	/// <param name="tilt">後ろへ倒す角度（度。見下ろすカメラに画面を向ける）</param>
	/// <returns>TvScreen</returns>
	static TvScreen* Create(Scene& scene, int layer, const Vector3& screenBottom, float scale, float tilt);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="screen">画面のマテリアル</param>
	/// <param name="idleTexture">何も映していないときの画像（番組のロゴ）</param>
	TvScreen(Material* screen, int idleTexture);

	const char* GetTypeName() const override;
	void Update() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 画像を映す（砂嵐をはさんで切り替える）
	/// </summary>
	/// <param name="textureHandle">画像</param>
	void ShowImage(int textureHandle);

	/// <summary>
	/// 何も映していないとき（番組のロゴ）に戻す
	/// </summary>
	void ShowIdle();

	/// <summary>
	/// ずっと乗せておく砂嵐の強さ（電波が乱れている間など）
	/// </summary>
	/// <param name="amount">強さ（0〜1）</param>
	void SetStatic(float amount);

	/// <summary>
	/// 残り時間のバーを出す
	/// </summary>
	/// <param name="ratio">残りの割合（0〜1）</param>
	void SetTimer(float ratio);

	/// <summary>
	/// 残り時間のバーを消す
	/// </summary>
	void HideTimer();

	/// <summary>
	/// 電源を入れる / 切る（停電などの演出）
	/// </summary>
	/// <param name="isOn">入れるなら true</param>
	void SetPower(bool isOn);

	/// <summary>
	/// 明るさにかける倍率（停電で暗くする）
	/// </summary>
	/// <param name="scale">倍率（1 でふつう）</param>
	void SetBrightnessScale(float scale);

	/// <summary>
	/// 新しい画像を映した回数（ロゴに戻すのは数えない。TvIndicator が「新しいお題が出た」ことに気づくために使う）
	/// </summary>
	/// <returns>回数</returns>
	int GetContentVersion() const;

	/// <summary>
	/// 画面の中心のおおよその位置（ワールド座標）
	/// </summary>
	/// <returns>位置</returns>
	Vector3 GetScreenCenter() const;

private:
	// 切り替えの砂嵐の長さ（秒）。半分のところで画像が替わる
	static constexpr float SWITCH_TIME = 0.4f;

	// 電源の入り切りにかける時間（秒）
	static constexpr float POWER_TIME = 0.35f;

	// 画面の下のふちから中心までの高さ（m。拡大率 0.009 のときの目安。矢印で指す位置に使うだけなので大まかでよい）
	static constexpr float SCREEN_CENTER_HEIGHT = 2.0f;

	// マテリアルの値の名前
	static constexpr const char* STATIC = "_Static";
	static constexpr const char* POWER = "_Power";
	static constexpr const char* TIMER = "_Timer";
	static constexpr const char* BRIGHTNESS = "_Brightness";
	static constexpr const char* CURVATURE = "_Curvature";
	static constexpr const char* SCANLINE_STRENGTH = "_ScanlineStrength";
	static constexpr const char* MASK_STRENGTH = "_MaskStrength";

	/// <summary>
	/// マテリアルに今の値を入れる
	/// </summary>
	void ApplyMaterial();

	Material* screen_ = nullptr;
	int idleTexture_ = -1;
	int pendingTexture_ = -1;		// 砂嵐の途中で替える画像（-1 なら替えない）
	float switchTimer_ = 0.0f;		// 切り替えの砂嵐の残り時間（秒）
	float baseStatic_ = 0.0f;
	float power_ = 1.0f;
	float powerTarget_ = 1.0f;
	float timer_ = -1.0f;
	float brightnessScale_ = 1.0f;
	int contentVersion_ = 0;
	Vector3 screenCenterLocal_;	// 画面の中心のおおよその位置（テレビのローカル座標）

	// 調整用パラメータ
	float brightness_ = 1.25f;
	float curvature_ = 0.08f;
	float scanlineStrength_ = 0.3f;
	float maskStrength_ = 0.22f;
};
