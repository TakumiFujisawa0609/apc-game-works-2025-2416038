#include "Game/Stage/Panel.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/BoxCollider.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// シェーダーの値の名前（LcdPanelPS.hlsl）
	constexpr const char* IDLE_COLOR_A = "_IdleColorA";
	constexpr const char* IDLE_COLOR_B = "_IdleColorB";
	constexpr const char* WARNING_COLOR = "_WarningColor";
	constexpr const char* FLASH_COLOR = "_FlashColor";
	constexpr const char* PIXEL_GRID = "_PixelGrid";
	constexpr const char* BRIGHTNESS = "_Brightness";
	constexpr const char* POWER = "_Power";
	constexpr const char* WARNING = "_Warning";
	constexpr const char* CONTENT = "_Content";
	constexpr const char* GLITCH = "_Glitch";
	constexpr const char* DANGER = "_Danger";
	constexpr const char* FLASH = "_Flash";
	constexpr const char* SEED = "_Seed";

	// 状態の表示名
	const char* const STATE_NAMES[] = { "ACTIVE（乗れる）", "DROPPING（落ちている）", "DROPPED（消えている）", "RISING（戻っている）" };

	/// <summary>
	/// 0〜1 を、ゆっくり始まりゆっくり終わる形にする
	/// </summary>
	/// <param name="t">割合（0〜1）</param>
	/// <returns>なめらかにした割合</returns>
	float SmoothStep(float t)
	{
		t = Mathf::Clamp01(t);
		return t * t * (3.0f - 2.0f * t);
	}
}

Panel::Panel(int index)
	: index_(index)
{
	// パネルごとに模様をずらす（同じ動きが 9 枚並ぶと単調に見えるので）
	seed_ = static_cast<float>(index) * 2.39f;
}

const char* Panel::GetTypeName() const
{
	return "Panel";
}

void Panel::Start()
{
	// シーンを組み立てた後に、保存した Transform で動かされているかもしれないので覚え直す
	homePosition_ = GetTransform()->GetPosition();
}

void Panel::Awake()
{
	renderer_ = GetComponent<PrimitiveRenderer>();
	collider_ = GetComponent<BoxCollider>();
	homePosition_ = GetTransform()->GetPosition();
	if (renderer_ != nullptr)
	{
		renderer_->GetMaterial().SetShader(Shader::Find(SHADER_NAME));
	}
}

void Panel::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	if (deltaTime <= 0.0f)
	{
		return;
	}
	UpdateMovement(deltaTime);

	// 警告：残り時間が減るほど点滅を速くする（「もうすぐ来る」が見て分かるように）
	if (warningTime_ > 0.0f)
	{
		warningTime_ = Mathf::Max(0.0f, warningTime_ - deltaTime);
		const float progress = warningDuration_ > 0.0f ? 1.0f - warningTime_ / warningDuration_ : 1.0f;
		warningPhase_ = Mathf::Repeat(warningPhase_ + Mathf::Lerp(WARNING_BLINK_START, WARNING_BLINK_END, progress) * deltaTime, 1.0f);
	}

	content_ = Mathf::MoveTowards(content_, contentTarget_, contentSpeed_ * deltaTime);
	flash_ = Mathf::Max(0.0f, flash_ - flashSpeed_ * deltaTime);
	impactGlitch_ = Mathf::Max(0.0f, impactGlitch_ - IMPACT_GLITCH_DECAY * deltaTime);

	ApplyMaterial();
}

void Panel::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("番号: %d　状態: %s", index_, STATE_NAMES[static_cast<int>(state_)]);
	ImGui::Text("警告の残り: %.2f 秒　映像: %.2f　電源: %.2f", warningTime_, content_, power_);
	if (ImGui::Button("警告 (2 秒)"))
	{
		ShowWarning(warningColor_, 2.0f);
	}
	ImGui::SameLine();
	if (ImGui::Button("光らせる"))
	{
		Flash(Color::WHITE, 0.4f);
	}
	ImGui::SameLine();
	if (ImGui::Button(IsSolid() ? "落とす" : "戻す"))
	{
		if (IsSolid())
		{
			Drop();
		}
		else
		{
			Restore();
		}
	}
	ImGui::SliderFloat("乱れ", &glitch_, 0.0f, 1.0f);
	ImGui::ColorEdit3("警告の色", &warningColor_.r);
#endif
}

int Panel::GetIndex() const
{
	return index_;
}

PANEL_STATE Panel::GetState() const
{
	return state_;
}

bool Panel::IsSolid() const
{
	return state_ == PANEL_STATE::ACTIVE;
}

Vector3 Panel::GetTopCenter() const
{
	const Vector3 scale = GetTransform()->GetLossyScale();
	return homePosition_ + Vector3::UP * (scale.y * 0.5f);
}

void Panel::ShowWarning(const Color& color, float duration)
{
	warningColor_ = color;
	warningDuration_ = Mathf::Max(duration, 0.01f);
	warningTime_ = warningDuration_;
	warningPhase_ = 0.0f;
}

bool Panel::IsWarning() const
{
	return warningTime_ > 0.0f;
}

void Panel::ClearWarning()
{
	warningTime_ = 0.0f;
}

void Panel::ShowContent(int textureHandle, float fadeTime)
{
	if (renderer_ != nullptr && textureHandle != -1)
	{
		renderer_->GetMaterial().SetTexture(Material::MAIN_TEXTURE, textureHandle);
	}
	contentTarget_ = 1.0f;
	contentSpeed_ = fadeTime > 0.0f ? 1.0f / fadeTime : 1000.0f;
}

void Panel::HideContent(float fadeTime)
{
	contentTarget_ = 0.0f;
	contentSpeed_ = fadeTime > 0.0f ? 1.0f / fadeTime : 1000.0f;
}

void Panel::Flash(const Color& color, float duration)
{
	flashColor_ = color;
	flash_ = 1.0f;
	flashSpeed_ = duration > 0.0f ? 1.0f / duration : 1000.0f;
}

void Panel::Drop()
{
	if (state_ != PANEL_STATE::ACTIVE)
	{
		return;
	}
	state_ = PANEL_STATE::DROPPING;
	stateTimer_ = 0.0f;
	warningTime_ = 0.0f;
	// 乗れなくするのは落ち始めた瞬間（見た目より先に足場を消すと「すり抜けた」ように見えるので、同時にする）
	if (collider_ != nullptr)
	{
		collider_->SetEnabled(false);
	}
}

void Panel::Restore()
{
	if (state_ == PANEL_STATE::ACTIVE || state_ == PANEL_STATE::RISING)
	{
		return;
	}
	state_ = PANEL_STATE::RISING;
	stateTimer_ = 0.0f;
}

void Panel::SetGlitch(float glitch)
{
	glitch_ = Mathf::Clamp01(glitch);
}

void Panel::Impact(float strength)
{
	impactGlitch_ = Mathf::Max(impactGlitch_, Mathf::Clamp01(strength));
	Flash(Color::WHITE, IMPACT_FLASH_TIME);
}

void Panel::SetAppearance(const Color& idleColorA, const Color& idleColorB, float brightness, float pixelCount, float danger)
{
	if (renderer_ == nullptr)
	{
		return;
	}
	Material& material = renderer_->GetMaterial();
	material.SetColor(IDLE_COLOR_A, idleColorA);
	material.SetColor(IDLE_COLOR_B, idleColorB);
	material.SetFloat(BRIGHTNESS, brightness);
	material.SetVector(PIXEL_GRID, pixelCount, pixelCount);
	material.SetFloat(DANGER, danger);
}

void Panel::UpdateMovement(float deltaTime)
{
	stateTimer_ += deltaTime;
	Transform* transform = GetTransform();
	switch (state_)
	{
	case PANEL_STATE::ACTIVE:
		power_ = Mathf::MoveTowards(power_, 1.0f, deltaTime / POWER_OFF_TIME);
		break;

	case PANEL_STATE::DROPPING:
	{
		// 先に画面が消え、少し遅れて加速しながら落ちる
		power_ = Mathf::MoveTowards(power_, 0.0f, deltaTime / POWER_OFF_TIME);
		const float t = Mathf::Clamp01(stateTimer_ / DROP_TIME);
		transform->SetPosition(homePosition_ - Vector3::UP * (DROP_DEPTH * t * t));
		if (t >= 1.0f)
		{
			state_ = PANEL_STATE::DROPPED;
			stateTimer_ = 0.0f;
		}
		break;
	}

	case PANEL_STATE::DROPPED:
		power_ = 0.0f;
		break;

	case PANEL_STATE::RISING:
	{
		const float t = SmoothStep(stateTimer_ / RISE_TIME);
		transform->SetPosition(homePosition_ - Vector3::UP * (DROP_DEPTH * (1.0f - t)));
		power_ = t;
		if (stateTimer_ >= RISE_TIME)
		{
			transform->SetPosition(homePosition_);
			state_ = PANEL_STATE::ACTIVE;
			stateTimer_ = 0.0f;
			if (collider_ != nullptr)
			{
				collider_->SetEnabled(true);
			}
			// 戻ったことが分かるように一瞬光らせる
			Flash(Color::WHITE, 0.35f);
		}
		break;
	}
	}
}

void Panel::ApplyMaterial()
{
	if (renderer_ == nullptr)
	{
		return;
	}
	// 点滅：前半は点き、後半は弱くなる（完全に消すと「警告が終わった」と見間違えるので 0.35 は残す）
	float warning = 0.0f;
	if (warningTime_ > 0.0f)
	{
		warning = warningPhase_ < 0.5f ? 1.0f : 0.35f;
	}

	Material& material = renderer_->GetMaterial();
	material.SetFloat(POWER, power_);
	material.SetFloat(WARNING, warning);
	material.SetColor(WARNING_COLOR, warningColor_);
	material.SetFloat(CONTENT, content_);
	material.SetFloat(GLITCH, Mathf::Max(glitch_, impactGlitch_));
	material.SetFloat(FLASH, flash_);
	material.SetColor(FLASH_COLOR, flashColor_);
	material.SetFloat(SEED, seed_);
}
