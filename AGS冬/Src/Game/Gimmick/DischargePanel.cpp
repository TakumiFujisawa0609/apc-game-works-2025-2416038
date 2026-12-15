#include "Game/Gimmick/DischargePanel.h"

#include <algorithm>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Rendering/RenderState.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Gimmick/SweepLaser.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

namespace
{
	// 予告の色（黄色）と、放電の光の色
	const Color WARNING_COLOR = Color(1.0f, 0.85f, 0.05f);
	const Color DISCHARGE_FLASH_COLOR = Color(1.0f, 0.95f, 0.6f);

	// 予告の間に、パネルの映像を乱す強さ（最後に向けて強くする）
	constexpr float WARNING_GLITCH = 0.45f;

	// 電気の筋の長さ（予告の火花 / 放電）
	constexpr float SPARK_LENGTH = 0.6f;
	constexpr float ARC_LENGTH = 2.2f;

	// 筋を出す範囲（パネルの中心からの距離。m）
	constexpr float ARC_AREA = PanelGrid::PANEL_SIZE * 0.45f;

	// マテリアルの値の名前
	constexpr const char* CHARGE = "_Charge";
	constexpr const char* INTENSITY = "_Intensity";
	constexpr const char* CORE_COLOR = "_CoreColor";
}

std::vector<int> DischargePanel::MakePattern(DISCHARGE_PATTERN pattern, int count, std::mt19937& random)
{
	std::vector<int> indices;
	std::uniform_int_distribution<int> line(0, PanelGrid::SIZE - 1);
	switch (pattern)
	{
	case DISCHARGE_PATTERN::ROW:
	{
		const int row = line(random);
		for (int column = 0; column < PanelGrid::SIZE; ++column)
		{
			indices.push_back(row * PanelGrid::SIZE + column);
		}
		break;
	}
	case DISCHARGE_PATTERN::COLUMN:
	{
		const int column = line(random);
		for (int row = 0; row < PanelGrid::SIZE; ++row)
		{
			indices.push_back(row * PanelGrid::SIZE + column);
		}
		break;
	}
	case DISCHARGE_PATTERN::CROSS:
		indices = { 1, 3, 4, 5, 7 };
		break;
	case DISCHARGE_PATTERN::CHECKER:
		indices = { 0, 2, 4, 6, 8 };
		break;
	case DISCHARGE_PATTERN::RING:
		indices = { 0, 1, 2, 3, 5, 6, 7, 8 };
		break;
	case DISCHARGE_PATTERN::RANDOM:
	case DISCHARGE_PATTERN::COUNT:
	default:
	{
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			indices.push_back(i);
		}
		std::shuffle(indices.begin(), indices.end(), random);
		indices.resize(static_cast<size_t>(std::clamp(count, 1, PanelGrid::PANEL_COUNT - 1)));
		break;
	}
	}
	return indices;
}

DischargePanel::DischargePanel(const GimmickContext& context, const DischargeSettings& settings, const std::vector<int>& panelIndices)
	: Gimmick(context)
	, settings_(settings)
	, panelIndices_(panelIndices)
	, random_(std::random_device{}())
{
	SetTimes(settings_.warningTime, 0.0f);
}

const char* DischargePanel::GetTypeName() const
{
	return "DischargePanel";
}

void DischargePanel::Start()
{
	GameObject* owner = GetGameObject();
	Scene* scene = owner->GetScene();
	Shader* shader = Shader::Find(SweepLaser::BEAM_SHADER_NAME);

	// 電気の筋（細い光の棒を、毎回ばらばらな向きに置き直す）
	const int arcTotal = static_cast<int>(panelIndices_.size()) * std::max(settings_.arcCount, 1);
	for (int i = 0; i < arcTotal; ++i)
	{
		GameObject* arc = scene->CreateGameObject("Arc");
		arc->SetLayer(owner->GetLayer());
		arc->GetTransform()->SetParent(GetTransform(), false);
		PrimitiveRenderer* renderer = arc->AddComponent<PrimitiveRenderer>(PRIMITIVE_TYPE::CUBE);
		Material& material = renderer->GetMaterial();
		material.SetShader(shader);
		material.SetTransparent(true);
		material.SetBlendMode(BLEND_MODE::ADDITIVE);
		material.SetZWrite(false);
		material.SetColor(Material::BASE_COLOR, Color(ARC_RED, ARC_GREEN, ARC_BLUE));
		material.SetColor(CORE_COLOR, Color::WHITE);
		material.SetFloat(CHARGE, 1.0f);
		material.SetFloat(INTENSITY, ARC_INTENSITY);
		arc->SetActive(false);
		arcs_.push_back(arc->GetTransform());
	}

	if (context_.grid != nullptr)
	{
		for (int index : panelIndices_)
		{
			context_.grid->GetPanel(index)->ShowWarning(WARNING_COLOR, settings_.warningTime);
		}
	}

	loopSound_ = owner->AddComponent<AudioSource>(Resources::LoadAudioClip(GameAudio::LASER_SE_PATH), AUDIO_GROUP::SE);
	loopSound_->SetLoop(true);
	loopSound_->SetPlayOnStart(false);
}

void DischargePanel::OnDestroy()
{
	if (loopSound_ != nullptr)
	{
		loopSound_->Stop();
	}
}

void DischargePanel::Cancel()
{
	ResetPanels();
}

bool DischargePanel::UsesPanel(int panelIndex) const
{
	return GetPhase() != GIMMICK_PHASE::FINISH && std::find(panelIndices_.begin(), panelIndices_.end(), panelIndex) != panelIndices_.end();
}

void DischargePanel::UpdateWarning(float progress, float deltaTime)
{
	// 予告の後半は、映像が乱れ、小さな火花が散る（「もうすぐ来る」）
	if (context_.grid != nullptr)
	{
		for (int index : panelIndices_)
		{
			context_.grid->GetPanel(index)->SetGlitch(progress * progress * WARNING_GLITCH);
		}
	}
	arcTimer_ -= deltaTime;
	if (arcTimer_ <= 0.0f)
	{
		arcTimer_ = ARC_REFRESH_TIME * 2.0f;
		const float spark = Mathf::Clamp01((progress - SPARK_START) / (1.0f - SPARK_START));
		RefreshArcs(spark * 0.5f, SPARK_LENGTH);
	}
}

void DischargePanel::OnActivate()
{
	ShakeCamera(SHAKE);
	if (loopSound_ != nullptr)
	{
		loopSound_->Play();
	}
	arcTimer_ = 0.0f;
	flashTimer_ = 0.0f;
}

void DischargePanel::UpdateActive(float time, float deltaTime)
{
	arcTimer_ -= deltaTime;
	if (arcTimer_ <= 0.0f)
	{
		arcTimer_ = ARC_REFRESH_TIME;
		RefreshArcs(1.0f, ARC_LENGTH);
	}
	flashTimer_ -= deltaTime;
	if (flashTimer_ <= 0.0f && context_.grid != nullptr)
	{
		flashTimer_ = FLASH_INTERVAL;
		for (int index : panelIndices_)
		{
			Panel* panel = context_.grid->GetPanel(index);
			panel->Flash(DISCHARGE_FLASH_COLOR, FLASH_INTERVAL);
			panel->SetGlitch(0.8f);
		}
	}

	// 放電しているパネルの上で、低いところにいたら当たり（跳んでいればかわせる）
	if (context_.grid != nullptr)
	{
		const Vector3 foot = GetPlayerFoot();
		const int index = context_.grid->FindPanelIndex(foot);
		if (index >= 0 && std::find(panelIndices_.begin(), panelIndices_.end(), index) != panelIndices_.end())
		{
			const Vector3 top = context_.grid->GetPanelTop(index);
			if (foot.y < top.y + settings_.safeHeight)
			{
				Vector3 away(foot.x - top.x, 0.0f, foot.z - top.z);
				if (away.SqrMagnitude() < 0.01f)
				{
					away = Vector3(-top.x, 0.0f, -top.z);
				}
				if (away.SqrMagnitude() < 0.01f)
				{
					away = Vector3(0.0f, 0.0f, -1.0f);
				}
				DamagePlayer(away.Normalized() * settings_.knockback + Vector3::UP * KNOCKBACK_UP);
			}
		}
	}

	if (time >= settings_.activeTime)
	{
		if (loopSound_ != nullptr)
		{
			loopSound_->Stop();
		}
		RefreshArcs(0.0f, 0.0f);
		ResetPanels();
		FinishActive();
	}
}

void DischargePanel::RefreshArcs(float visibleRatio, float maxLength)
{
	if (context_.grid == nullptr || panelIndices_.empty())
	{
		return;
	}
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);
	std::uniform_real_distribution<float> area(-ARC_AREA, ARC_AREA);
	const size_t perPanel = arcs_.size() / panelIndices_.size();
	for (size_t i = 0; i < arcs_.size(); ++i)
	{
		Transform* arc = arcs_[i];
		const bool isVisible = unit(random_) < visibleRatio;
		arc->GetGameObject()->SetActive(isVisible);
		if (!isVisible)
		{
			continue;
		}
		// パネルの上の 1 点から、斜め上へ伸びる筋
		const Vector3 top = context_.grid->GetPanelTop(panelIndices_[std::min(i / std::max<size_t>(perPanel, 1), panelIndices_.size() - 1)]);
		const Vector3 start = top + Vector3(area(random_), 0.02f, area(random_));
		const float length = maxLength * (0.4f + 0.6f * unit(random_));
		Vector3 direction(unit(random_) - 0.5f, 0.6f + unit(random_), unit(random_) - 0.5f);
		direction = direction.Normalized();
		arc->SetPosition(start + direction * (length * 0.5f));
		arc->SetRotation(Quaternion::LookRotation(direction, Vector3(1.0f, 0.0f, 0.0f)));
		arc->SetLocalScale(Vector3(ARC_THICKNESS, ARC_THICKNESS, length));
	}
}

void DischargePanel::ResetPanels()
{
	if (hasReset_ || context_.grid == nullptr)
	{
		return;
	}
	hasReset_ = true;
	for (int index : panelIndices_)
	{
		Panel* panel = context_.grid->GetPanel(index);
		panel->ClearWarning();
		panel->SetGlitch(0.0f);
	}
}
