#include "Engine/Rendering/RenderPipeline.h"

#include <memory>
#include <DxLib.h>
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/PostEffect.h"
#include "Engine/Scene/GameObject.h"

int RenderPipeline::width_ = 0;
int RenderPipeline::height_ = 0;
int RenderPipeline::sceneScreen_ = -1;
int RenderPipeline::tempScreens_[2] = { -1, -1 };
bool RenderPipeline::isOffscreen_ = false;
bool RenderPipeline::isDepthBorrowed_ = false;
bool RenderPipeline::isPostEffectsEnabled_ = true;
std::vector<PostEffect*> RenderPipeline::effects_;

bool RenderPipeline::Initialize(int width, int height)
{
	width_ = width;
	height_ = height;

	// 3D を描く画像（Z バッファ付き）と、エフェクトを交互にかけるための画像 2 枚
	sceneScreen_ = MakeScreen(width, height, FALSE);
	tempScreens_[0] = MakeScreen(width, height, FALSE);
	tempScreens_[1] = MakeScreen(width, height, FALSE);
	return sceneScreen_ != -1 && tempScreens_[0] != -1 && tempScreens_[1] != -1;
}

bool RenderPipeline::Resize(int width, int height)
{
	const int screens[] = { sceneScreen_, tempScreens_[0], tempScreens_[1] };
	for (int screen : screens)
	{
		if (screen != -1)
		{
			DeleteGraph(screen);
		}
	}
	// 登録されているエフェクトはそのまま。画像だけ作り直す
	return Initialize(width, height);
}

void RenderPipeline::Finalize()
{
	const int screens[] = { sceneScreen_, tempScreens_[0], tempScreens_[1] };
	for (int screen : screens)
	{
		if (screen != -1)
		{
			DeleteGraph(screen);
		}
	}
	sceneScreen_ = -1;
	tempScreens_[0] = -1;
	tempScreens_[1] = -1;
	effects_.clear();
}

void RenderPipeline::BeginScene()
{
	CollectEffects();
	isOffscreen_ = !effects_.empty() && sceneScreen_ != -1;
	SetDrawScreen(isOffscreen_ ? sceneScreen_ : DX_SCREEN_BACK);

	// メインカメラの背景色で塗りつぶす
	if (const Camera* camera = Camera::GetMain())
	{
		const Color background = camera->GetBackgroundColor();
		SetBackgroundColor(static_cast<int>(background.r * 255.0f), static_cast<int>(background.g * 255.0f), static_cast<int>(background.b * 255.0f));
	}
	ClearDrawScreen();
}

void RenderPipeline::EndScene()
{
	if (!isOffscreen_)
	{
		return;
	}

	// エフェクトを順にかける（結果の画像を次の元にする）
	int source = sceneScreen_;
	for (size_t i = 0; i < effects_.size(); ++i)
	{
		const int destination = tempScreens_[i % 2];
		effects_[i]->Render(source, destination);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetDrawBright(255, 255, 255);
		source = destination;
	}

	// 裏画面に写す
	SetDrawScreen(DX_SCREEN_BACK);
	ClearDrawScreen();
	Graphics::Blit(source, DX_SCREEN_BACK);

	// この後のデバッグ表示（コライダの線など）が 3D の前後関係で隠れるよう、3D を描いたときの Z バッファを使う。
	// SetDrawScreen でカメラの設定が初期化されるので、もう一度カメラを適用する
	isDepthBorrowed_ = SetDrawZBuffer(sceneScreen_) == 0;
	if (const Camera* camera = Camera::GetMain())
	{
		camera->Apply();
	}
}

void RenderPipeline::RestoreDepthBuffer()
{
	if (isDepthBorrowed_)
	{
		SetDrawZBuffer(-1);
		isDepthBorrowed_ = false;
	}
}

int RenderPipeline::GetWidth()
{
	return width_;
}

int RenderPipeline::GetHeight()
{
	return height_;
}

int RenderPipeline::GetActiveEffectCount()
{
	return isOffscreen_ ? static_cast<int>(effects_.size()) : 0;
}

void RenderPipeline::SetPostEffectsEnabled(bool isEnabled)
{
	isPostEffectsEnabled_ = isEnabled;
}

bool RenderPipeline::IsPostEffectsEnabled()
{
	return isPostEffectsEnabled_;
}

void RenderPipeline::CollectEffects()
{
	effects_.clear();
	const Camera* camera = Camera::GetMain();
	if (!isPostEffectsEnabled_ || camera == nullptr || !camera->IsActiveAndEnabled())
	{
		return;
	}
	for (const std::unique_ptr<Component>& component : camera->GetGameObject()->GetComponents())
	{
		PostEffect* effect = dynamic_cast<PostEffect*>(component.get());
		if (effect != nullptr && effect->IsEnabled())
		{
			effects_.push_back(effect);
		}
	}
}
