#pragma once

#include "Game/Gimmick/Gimmick.h"

class BlobShadow;
class BoxCollider;
class Panel;

// 重りの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct WeightSettings
{
	float warningTime = 1.8f;	// 予告の時間（秒）
	float fallHeight = 18.0f;	// どの高さから落ちるか（m。パネルの上面から）
	float fallTime = 0.4f;		// 落ちるのにかかる時間（秒）
	float stayTime = 0.8f;		// 着地してから沈み始めるまで（秒）
	float sinkTime = 0.6f;		// パネルに沈んで消えるまで（秒）
	float size = 4.6f;			// 重りの横幅（m。パネルは 5.7 m）
	float knockback = 9.0f;		// 当たったときに外へ飛ばす速さ（m/秒）
	float shake = 0.6f;			// 着地で画面を揺らす強さ（0〜1）
};

// 重り（100kg）：選ばれたパネルに落ちてくる
// 予告：パネルが赤く点滅し、空から影が近づく → 落下 → 着地で画面が揺れ、パネルの映像が乱れる → しばらく置かれた後、パネルに沈んで消える
// 着地の瞬間にそのパネルの上にいるとダメージ。置かれている間は壁になって通れない。
class FallingWeight : public Gimmick
{
public:
	// 重りのモデル（旧版と同じ）
	static constexpr const char* MODEL_PATH = "Resource/Model/Gimmick/100kg.mv1";

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="panelIndex">落ちる先のパネルの番号</param>
	FallingWeight(const GimmickContext& context, const WeightSettings& settings, int panelIndex);

	const char* GetTypeName() const override;
	void Start() override;
	bool UsesPanel(int panelIndex) const override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;
	void UpdateFinish(float progress, float deltaTime) override;

private:
	// 予告の色
	static constexpr float WARNING_RED = 1.0f;
	static constexpr float WARNING_GREEN = 0.15f;
	static constexpr float WARNING_BLUE = 0.1f;

	// 影の大きさ（重りの横幅に対する割合）
	static constexpr float SHADOW_SCALE = 0.55f;

	// 着地の瞬間に、上に跳ねる速さ（m/秒。吹き飛ばしを床に沿わせず、少し浮かせる）
	static constexpr float KNOCKBACK_UP = 5.0f;

	/// <summary>
	/// 着地したときの処理（当たり判定・揺れ・音）
	/// </summary>
	void Land();

	WeightSettings settings_;
	int panelIndex_ = 0;
	Panel* panel_ = nullptr;
	Vector3 landPosition_;
	float height_ = 2.0f;
	bool hasLanded_ = false;
	BoxCollider* collider_ = nullptr;
	BlobShadow* shadow_ = nullptr;
};
