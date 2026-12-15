#include "Game/Gimmick/FruitQuiz.h"

#include <algorithm>
#include <vector>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/TvScreen.h"
#include "Game/UI/GameHud.h"

namespace
{
	// 果物の画像（油絵風。FRUIT の順）
	const char* const TEXTURE_PATHS[] =
	{
		"Resource/Texture/Fruit/Apple.png",
		"Resource/Texture/Fruit/Banana.png",
		"Resource/Texture/Fruit/Grape.png",
		"Resource/Texture/Fruit/Pear.png",
	};

	// 正解のパネルを知らせる色
	const Color SAFE_COLOR = Color(0.3f, 1.0f, 0.45f);

	constexpr int FRUIT_COUNT = static_cast<int>(FRUIT::COUNT);
}

const char* FruitQuiz::GetTexturePath(FRUIT fruit)
{
	const int index = std::clamp(static_cast<int>(fruit), 0, FRUIT_COUNT - 1);
	return TEXTURE_PATHS[index];
}

FruitQuiz::Layout FruitQuiz::MakeLayout(std::mt19937& random, int answerCount, FRUIT& outAnswer)
{
	std::uniform_int_distribution<int> fruitDistribution(0, FRUIT_COUNT - 1);
	outAnswer = static_cast<FRUIT>(fruitDistribution(random));

	// お題の果物を決めた数だけ入れ、残りはほかの果物を 1 枚ずつ必ず入れてから、ばらばらに埋める
	// （お題以外が 1 種類しか無いと、「お題じゃない方」を覚えるだけで解けてしまうので）
	const int count = std::clamp(answerCount, 1, PanelGrid::PANEL_COUNT - (FRUIT_COUNT - 1));
	std::vector<FRUIT> fruits(static_cast<size_t>(count), outAnswer);
	std::vector<FRUIT> others;
	for (int i = 0; i < FRUIT_COUNT; ++i)
	{
		if (static_cast<FRUIT>(i) != outAnswer)
		{
			others.push_back(static_cast<FRUIT>(i));
		}
	}
	fruits.insert(fruits.end(), others.begin(), others.end());
	std::uniform_int_distribution<int> otherDistribution(0, static_cast<int>(others.size()) - 1);
	while (static_cast<int>(fruits.size()) < PanelGrid::PANEL_COUNT)
	{
		fruits.push_back(others[static_cast<size_t>(otherDistribution(random))]);
	}
	std::shuffle(fruits.begin(), fruits.end(), random);

	Layout layout{};
	std::copy(fruits.begin(), fruits.end(), layout.begin());
	return layout;
}

FruitQuiz::FruitQuiz(const GimmickContext& context, const QuizSettings& settings, const Layout& layout, FRUIT answer)
	: Gimmick(context)
	, settings_(settings)
	, layout_(layout)
	, answer_(answer)
{
	// 後片付けは、落ちたパネルが戻りきるまで待つ（戻る途中で次のギミックが始まらないように）
	SetTimes(settings_.memorizeTime, Panel::RISE_TIME);
}

const char* FruitQuiz::GetTypeName() const
{
	return "FruitQuiz";
}

void FruitQuiz::Start()
{
	// 床に果物を映す
	if (context_.grid != nullptr)
	{
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			context_.grid->GetPanel(i)->ShowContent(Resources::LoadTexture(GetTexturePath(layout_[i])), settings_.fadeTime);
		}
	}
	// テレビは砂嵐（お題はまだ秘密）
	if (context_.tv != nullptr)
	{
		context_.tv->SetStatic(MEMORIZE_STATIC);
	}
	if (context_.hud != nullptr)
	{
		context_.hud->ShowMessage("QUIZ!", Color(MESSAGE_RED, MESSAGE_GREEN, MESSAGE_BLUE), MEMORIZE_MESSAGE_TIME, "果物の場所を覚えて！");
	}
}

void FruitQuiz::Cancel()
{
	RestoreAll(0.0f);
}

void FruitQuiz::SetShuffle(bool isShuffle)
{
	isShuffle_ = isShuffle;
}

void FruitQuiz::UpdateWarning(float progress, float deltaTime)
{
	(void)deltaTime;
	if (isShuffle_ && !hasShuffled_ && progress >= SHUFFLE_PROGRESS)
	{
		hasShuffled_ = true;
		ShuffleTwoPanels();
	}
	// 覚える時間の残りを、テレビのバーで見せる
	if (context_.tv != nullptr)
	{
		context_.tv->SetTimer(1.0f - progress);
	}
}

void FruitQuiz::OnActivate()
{
	// 床の果物を消し、テレビにお題を映す
	if (context_.grid != nullptr)
	{
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			context_.grid->GetPanel(i)->HideContent(settings_.fadeTime);
		}
	}
	if (context_.tv != nullptr)
	{
		context_.tv->SetStatic(0.0f);
		context_.tv->ShowImage(Resources::LoadTexture(GetTexturePath(answer_)));
		context_.tv->SetTimer(1.0f);
	}
	if (context_.hud != nullptr)
	{
		// 大きい文字のフォント（funwari）には漢字が少ないので、かなで書く
		context_.hud->ShowMessage("どこだった？", Color(MESSAGE_RED, MESSAGE_GREEN, MESSAGE_BLUE), ANSWER_MESSAGE_TIME, "テレビと同じ果物があったパネルへ！");
	}
	if (context_.sound != nullptr)
	{
		context_.sound->PlayOneShot(Resources::LoadAudioClip(GameAudio::SUBMIT_SE_PATH));
	}
}

void FruitQuiz::UpdateActive(float time, float deltaTime)
{
	(void)deltaTime;
	if (!hasDropped_)
	{
		if (context_.tv != nullptr)
		{
			context_.tv->SetTimer(1.0f - time / Mathf::Max(settings_.answerTime, 0.01f));
		}
		if (time >= settings_.answerTime)
		{
			DropWrongPanels();
		}
		return;
	}
	if (time >= settings_.answerTime + settings_.dropTime)
	{
		RestoreAll(settings_.fadeTime);
		FinishActive();
	}
}

void FruitQuiz::DropWrongPanels()
{
	hasDropped_ = true;
	if (context_.tv != nullptr)
	{
		context_.tv->HideTimer();
	}
	if (context_.grid == nullptr)
	{
		return;
	}
	const int answerTexture = Resources::LoadTexture(GetTexturePath(answer_));
	for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
	{
		Panel* panel = context_.grid->GetPanel(i);
		if (layout_[i] == answer_)
		{
			// 正解のパネルには果物をもう一度映して「ここだった」と見せる
			panel->ShowContent(answerTexture, settings_.fadeTime * 0.5f);
			panel->Flash(SAFE_COLOR, SAFE_FLASH_TIME);
		}
		else
		{
			panel->Drop();
		}
	}
}

void FruitQuiz::RestoreAll(float fadeTime)
{
	if (hasRestored_)
	{
		return;
	}
	hasRestored_ = true;
	if (context_.grid != nullptr)
	{
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			Panel* panel = context_.grid->GetPanel(i);
			panel->HideContent(fadeTime);
			panel->Restore();
		}
	}
	if (context_.tv != nullptr)
	{
		context_.tv->SetStatic(0.0f);
		context_.tv->HideTimer();
		context_.tv->ShowIdle();
	}
}

void FruitQuiz::ShuffleTwoPanels()
{
	// 違う果物どうしを入れ替える（同じ果物だと、入れ替えても変わって見えない）
	// 果物の数は変わらないので、「お題以外の果物がどこかに 1 枚はある」決まりも崩れない。
	std::mt19937 random(std::random_device{}());
	std::uniform_int_distribution<int> pick(0, PanelGrid::PANEL_COUNT - 1);
	for (int attempt = 0; attempt < 32; ++attempt)
	{
		const int a = pick(random);
		const int b = pick(random);
		if (a == b || layout_[a] == layout_[b])
		{
			continue;
		}
		std::swap(layout_[a], layout_[b]);
		if (context_.grid != nullptr)
		{
			for (int index : { a, b })
			{
				Panel* panel = context_.grid->GetPanel(index);
				panel->ShowContent(Resources::LoadTexture(GetTexturePath(layout_[index])), settings_.fadeTime);
				panel->Flash(Color::WHITE, SHUFFLE_FLASH_TIME);
			}
		}
		if (context_.sound != nullptr)
		{
			context_.sound->PlayOneShot(Resources::LoadAudioClip(GameAudio::SUBMIT_SE_PATH));
		}
		return;
	}
}