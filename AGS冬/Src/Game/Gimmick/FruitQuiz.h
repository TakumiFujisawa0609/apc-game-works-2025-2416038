#pragma once

#include <array>
#include <random>
#include "Game/Gimmick/Gimmick.h"
#include "Game/Stage/PanelGrid.h"

// クイズに出す果物
enum class FRUIT
{
	APPLE,
	BANANA,
	GRAPE,
	PEAR,
	COUNT,
};

// クイズの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct QuizSettings
{
	float memorizeTime = 4.0f;		// 床に果物を見せる時間（秒）
	float answerTime = 3.5f;		// お題がテレビに出てから、床が落ちるまで（秒）
	float dropTime = 2.0f;			// 床が落ちている時間（秒）
	int answerPanelCount = 2;		// お題の果物が映るパネルの数（1〜3。少ないほど難しい）
	float fadeTime = 0.3f;			// 床の果物が出る / 消えるのにかける時間（秒）
};

// クイズ（Fall Guys の「パーフェクトマッチ」のような記憶ゲーム）
// 1. 9 枚のパネルに果物が映る（覚える。テレビは砂嵐で、残り時間のバーだけ出る）
// 2. 床の果物が消え、テレビにお題の果物が 1 つ映る（お題の果物があったパネルへ動く）
// 3. お題と違う果物だったパネルがすべて落ちる。乗っていたら落ちてダメージ
// 4. しばらくしてパネルが戻る
class FruitQuiz : public Gimmick
{
public:
	// パネルごとの果物の並び
	using Layout = std::array<FRUIT, PanelGrid::PANEL_COUNT>;

	/// <summary>
	/// 果物の画像のパス（読み込み・先読み用）
	/// </summary>
	/// <param name="fruit">果物</param>
	/// <returns>パス</returns>
	static const char* GetTexturePath(FRUIT fruit);

	/// <summary>
	/// 果物の並びとお題を、ばらばらに決める
	/// お題の果物は answerCount 枚に、ほかの 3 種類は残りのパネルに少なくとも 1 枚ずつ置く。
	/// </summary>
	/// <param name="random">乱数</param>
	/// <param name="answerCount">お題の果物を置くパネルの数（1〜3）</param>
	/// <param name="outAnswer">お題を入れる先</param>
	/// <returns>並び</returns>
	static Layout MakeLayout(std::mt19937& random, int answerCount, FRUIT& outAnswer);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="layout">パネルごとの果物</param>
	/// <param name="answer">お題</param>
	FruitQuiz(const GimmickContext& context, const QuizSettings& settings, const Layout& layout, FRUIT answer);

	const char* GetTypeName() const override;
	void Start() override;
	void Cancel() override;

	/// <summary>
	/// 覚えている途中で、2 枚のパネルの果物を入れ替えるようにする（Start より前に呼ぶ）
	/// </summary>
	/// <param name="isShuffle">入れ替えるなら true</param>
	void SetShuffle(bool isShuffle);

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;

private:
	// 覚える間、テレビに乗せる砂嵐の強さ（お題はまだ秘密、という見せ方）
	static constexpr float MEMORIZE_STATIC = 0.75f;

	// 正解のパネルを光らせる色と時間（秒）
	static constexpr float SAFE_FLASH_TIME = 0.6f;

	// 画面の上に出す文字の時間（秒）。3 人称では床を隠さないので、読める長さにする
	static constexpr float MEMORIZE_MESSAGE_TIME = 2.5f;	// 「果物の場所を覚えて！」
	static constexpr float ANSWER_MESSAGE_TIME = 2.0f;	// 「どこだった？」

	// 入れ替えを行う、覚える時間の割合
	static constexpr float SHUFFLE_PROGRESS = 0.55f;

	// 入れ替えたパネルを光らせる時間（秒。「ここが変わった」と気づけるように）
	static constexpr float SHUFFLE_FLASH_TIME = 0.4f;

	/// <summary>
	/// 違う果物の 2 枚を選んで入れ替える
	/// </summary>
	void ShuffleTwoPanels();

	// 文字の色
	static constexpr float MESSAGE_RED = 1.0f;
	static constexpr float MESSAGE_GREEN = 0.85f;
	static constexpr float MESSAGE_BLUE = 0.2f;

	/// <summary>
	/// 間違いのパネルを落とし、正解のパネルに果物をもう一度映す
	/// </summary>
	void DropWrongPanels();

	/// <summary>
	/// 床とテレビを元に戻す
	/// </summary>
	/// <param name="fadeTime">果物を消すのにかける時間（秒）</param>
	void RestoreAll(float fadeTime);

	QuizSettings settings_;
	Layout layout_{};
	FRUIT answer_ = FRUIT::APPLE;
	bool hasDropped_ = false;
	bool hasRestored_ = false;
	bool isShuffle_ = false;
	bool hasShuffled_ = false;
};
