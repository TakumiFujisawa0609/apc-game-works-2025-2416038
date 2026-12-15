#pragma once

#include <vector>
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class Panel;
class Scene;

// 3×3 の液晶パネルの床（ステージ）
// パネルを作って並べ、「何番のパネルはどこか」「この位置はどのパネルの上か」に答える。
// ギミックはここからパネルを受け取って頼みごとをする（Unity でいう Grid / Tilemap の役）。
// 番号は左手前（-X, -Z）が 0、右へ 1, 2、奥の列が 3〜5、いちばん奥が 6〜8。
class PanelGrid : public Component
{
public:
	// 1 辺のパネルの数
	static constexpr int SIZE = 3;

	// パネルの数
	static constexpr int PANEL_COUNT = SIZE * SIZE;

	// パネルの中心どうしの間隔（m）
	static constexpr float SPACING = 6.0f;

	// パネル 1 枚の大きさ（m）。間隔との差がすき間になる
	static constexpr float PANEL_SIZE = 5.7f;

	// パネルの厚さ（m）
	static constexpr float PANEL_THICKNESS = 0.6f;

	/// <summary>
	/// 床を作る（パネル 9 枚を子として作る）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="layer">パネルのレイヤー</param>
	/// <returns>作った床</returns>
	static PanelGrid* Create(Scene& scene, int layer);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="panels">並べたパネル（番号の順）</param>
	explicit PanelGrid(const std::vector<Panel*>& panels);

	const char* GetTypeName() const override;
	void Awake() override;
	void Update() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// パネルを番号で取る
	/// </summary>
	/// <param name="index">番号（0〜8）</param>
	/// <returns>パネル（範囲外なら nullptr）</returns>
	Panel* GetPanel(int index) const;

	/// <summary>
	/// パネルを列と行で取る
	/// </summary>
	/// <param name="column">列（0〜2。左から）</param>
	/// <param name="row">行（0〜2。手前から）</param>
	/// <returns>パネル（範囲外なら nullptr）</returns>
	Panel* GetPanel(int column, int row) const;

	/// <summary>
	/// 位置の真下にあるパネルの番号を求める（すき間も近いパネルに含める）
	/// </summary>
	/// <param name="position">位置（ワールド）</param>
	/// <returns>番号（床の外なら -1）</returns>
	int FindPanelIndex(const Vector3& position) const;

	/// <summary>
	/// パネルの上面の中心（ワールド）
	/// </summary>
	/// <param name="index">番号（0〜8）</param>
	/// <returns>上面の中心</returns>
	Vector3 GetPanelTop(int index) const;

	/// <summary>
	/// 乗れるパネルのうち、位置にいちばん近いものの番号を求める（落ちたプレイヤーを戻す場所）
	/// </summary>
	/// <param name="position">位置（ワールド）</param>
	/// <returns>番号（乗れるパネルが無ければ中央の 4）</returns>
	int FindNearestSolidPanel(const Vector3& position) const;

	/// <summary>
	/// 危険の色合いを設定する（残り時間が少ないとき赤くする）
	/// </summary>
	/// <param name="danger">強さ（0〜1）</param>
	void SetDanger(float danger);

	/// <summary>
	/// 全部のパネルの明るさにかける倍率（停電で暗くする）
	/// </summary>
	/// <param name="scale">倍率（1 でふつう）</param>
	void SetBrightnessScale(float scale);

	/// <summary>
	/// すべてのパネルの乱れを設定する
	/// </summary>
	/// <param name="glitch">強さ（0〜1）</param>
	void SetGlitch(float glitch);

	/// <summary>
	/// すべてのパネルを光らせる
	/// </summary>
	/// <param name="color">色</param>
	/// <param name="duration">消えるまでの時間（秒）</param>
	void FlashAll(const Color& color, float duration);

private:
	// 中央のパネルの番号
	static constexpr int CENTER_INDEX = 4;

	std::vector<Panel*> panels_;

	// 見た目（ImGui で調整して JSON に保存できる）
	Color idleColorA_ = Color(0.05f, 0.30f, 0.80f);
	Color idleColorB_ = Color(0.15f, 0.95f, 1.00f);
	float brightness_ = 1.4f;
	float pixelCount_ = 56.0f;
	float danger_ = 0.0f;
	float brightnessScale_ = 1.0f;	// 停電などで暗くする倍率（調整用ではないので保存しない）
};
