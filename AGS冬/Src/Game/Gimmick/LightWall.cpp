#include "Game/Gimmick/LightWall.h"

#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Rendering/RenderState.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

namespace
{
	// 壁の色（低い穴：水色、高い穴：黄緑。穴の高さを色でも見分けられるように）
	const Color LOW_HOLE_COLOR = Color(0.35f, 0.85f, 1.0f, 0.3f);
	const Color HIGH_HOLE_COLOR = Color(0.55f, 1.0f, 0.4f, 0.3f);

	// 穴のある列を知らせる色
	const Color GUIDE_COLOR = Color(0.3f, 1.0f, 0.45f);

	// マテリアルの値の名前
	constexpr const char* HOLE_CENTER = "_HoleCenter";
	constexpr const char* WALL_NORMAL = "_WallNormal";
	constexpr const char* HOLE_RADIUS = "_HoleRadius";
	constexpr const char* APPEAR = "_Appear";
	constexpr const char* DANGER = "_Danger";
}

LightWall::LightWall(const GimmickContext& context, const LightWallSettings& settings, SWEEP_DIRECTION direction, float holeSide, HOLE_HEIGHT holeHeight)
	: Gimmick(context)
	, settings_(settings)
	, direction_(direction)
	, holeHeightType_(holeHeight)
	, holeSide_(holeSide)
{
	SetTimes(settings_.warningTime, FADE_TIME);
	holeHeight_ = holeHeightType_ == HOLE_HEIGHT::LOW ? settings_.lowHoleHeight : settings_.highHoleHeight;
	forward_ = ToVector(direction_);
	side_ = ToSideVector(direction_);
}

const char* LightWall::GetTypeName() const
{
	return "LightWall";
}

void LightWall::Start()
{
	GameObject* owner = GetGameObject();
	travel_ = -GetSpawnDistance();

	// 壁：薄い箱。進む向きと直角に、床の幅いっぱいに広げる
	GameObject* wall = owner->GetScene()->CreateGameObject("Wall");
	wall->SetLayer(owner->GetLayer());
	wall->GetTransform()->SetParent(GetTransform(), false);
	wall->GetTransform()->SetLocalPosition(Vector3::UP * (settings_.wallHeight * 0.5f));
	const bool isAlongX = Mathf::Abs(side_.x) > 0.5f;
	wall->GetTransform()->SetLocalScale(isAlongX
		? Vector3(WALL_WIDTH, settings_.wallHeight, settings_.thickness)
		: Vector3(settings_.thickness, settings_.wallHeight, WALL_WIDTH));
	PrimitiveRenderer* renderer = wall->AddComponent<PrimitiveRenderer>(PRIMITIVE_TYPE::CUBE);
	material_ = &renderer->GetMaterial();
	material_->SetShader(Shader::Find(SHADER_NAME));
	material_->SetTransparent(true);
	material_->SetBlendMode(BLEND_MODE::ALPHA);
	material_->SetZWrite(false);
	material_->SetCullMode(CULL_MODE::OFF);
	material_->SetColor(Material::BASE_COLOR, holeHeightType_ == HOLE_HEIGHT::LOW ? LOW_HOLE_COLOR : HIGH_HOLE_COLOR);
	material_->SetVector(WALL_NORMAL, forward_.x, forward_.y, forward_.z);
	material_->SetFloat(HOLE_RADIUS, settings_.holeRadius);
	ApplyWall(0.0f, 0.0f);
}

void LightWall::UpdateWarning(float progress, float deltaTime)
{
	ApplyWall(progress * WARNING_APPEAR, 0.0f);

	// 穴のある列を、一定の間隔で緑に光らせる（「ここを通れ」）
	guideTimer_ -= deltaTime;
	if (guideTimer_ <= 0.0f)
	{
		guideTimer_ = GUIDE_INTERVAL;
		FlashGuidePanels();
	}
}

void LightWall::UpdateActive(float time, float deltaTime)
{
	(void)time;
	travel_ += settings_.speed * deltaTime;
	ApplyWall(1.0f, 1.0f);

	// 壁が体を通り抜けている間、体が穴に収まっていなければ当たり
	const Vector3 foot = GetPlayerFoot();
	const float playerAlong = foot.x * forward_.x + foot.z * forward_.z;
	const bool isCrossing = Mathf::Abs(playerAlong - travel_) < settings_.thickness * 0.5f + GetPlayerRadius();
	if (isCrossing && foot.y < settings_.wallHeight && !IsInsideHole(foot))
	{
		DamagePlayer(forward_ * settings_.knockback + Vector3::UP * KNOCKBACK_UP);
	}

	if (travel_ >= GetSpawnDistance())
	{
		FinishActive();
	}
}

void LightWall::UpdateFinish(float progress, float deltaTime)
{
	(void)deltaTime;
	ApplyWall(1.0f - progress, 0.0f);
}

bool LightWall::IsInsideHole(const Vector3& foot) const
{
	// 体を縦の線（足の少し上〜頭の少し下）とみなし、両端が穴の円の中にあれば収まっている
	const float radius = GetPlayerRadius();
	const float lateral = foot.x * side_.x + foot.z * side_.z - holeSide_;
	const float bottom = foot.y + radius - holeHeight_;
	const float top = foot.y + GetPlayerHeight() - radius - holeHeight_;
	const float limit = settings_.holeRadius - radius + settings_.tolerance;
	const float limitSquared = limit * limit;
	return lateral * lateral + bottom * bottom <= limitSquared && lateral * lateral + top * top <= limitSquared;
}

void LightWall::FlashGuidePanels()
{
	if (context_.grid == nullptr)
	{
		return;
	}
	for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
	{
		const Vector3 top = context_.grid->GetPanelTop(i);
		const float lateral = top.x * side_.x + top.z * side_.z;
		if (Mathf::Abs(lateral - holeSide_) < PanelGrid::SPACING * 0.5f)
		{
			context_.grid->GetPanel(i)->Flash(GUIDE_COLOR, GUIDE_FLASH_TIME);
		}
	}
}

void LightWall::ApplyWall(float appear, float danger)
{
	GetTransform()->SetPosition(forward_ * travel_);
	if (material_ == nullptr)
	{
		return;
	}
	const Vector3 holeCenter = forward_ * travel_ + side_ * holeSide_ + Vector3::UP * holeHeight_;
	material_->SetVector(HOLE_CENTER, holeCenter.x, holeCenter.y, holeCenter.z);
	material_->SetFloat(APPEAR, appear);
	material_->SetFloat(DANGER, danger);
}
