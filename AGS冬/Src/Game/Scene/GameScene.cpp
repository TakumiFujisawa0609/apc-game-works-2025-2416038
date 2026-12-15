#include "Game/Scene/GameScene.h"

#include "Engine/Audio/AudioSource.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Physics/CharacterController.h"
#include "Engine/Rendering/Bloom.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/ColorAdjustments.h"
#include "Engine/Rendering/Light.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/ShaderPostEffect.h"
#include "Engine/Rendering/Vignette.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/Text.h"
#include "Engine/UI/UIMenu.h"
#include "Engine/Core/Resources.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Camera/ThirdPersonCamera.h"
#include "Game/Common/BlobShadow.h"
#include "Game/Common/GameLayer.h"
#include "Game/Effect/DamageEffect.h"
#include "Game/Director/GameDirector.h"
#include "Game/Flow/GameFlow.h"
#include "Game/Gimmick/GimmickSpawner.h"
#include "Game/Player/PlayerAnimation.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerFigure.h"
#include "Game/Player/PlayerHealth.h"
#include "Game/Scene/TitleScene.h"
#include "Game/Stage/PanelGrid.h"
#include "Game/Stage/StudioLights.h"
#include "Game/Stage/TvScreen.h"
#include "Game/UI/ControlsHint.h"
#include "Game/UI/GameHud.h"
#include "Game/UI/TvIndicator.h"
#include "Game/UI/PauseMenu.h"

namespace
{
	// シーンを切り替えるときのフェードの時間（秒）
	constexpr float FADE_DURATION = 0.5f;

	// 結果のメニューの大きさ（基準解像度の単位）
	constexpr float RESULT_MENU_WIDTH = 460.0f;
	// 見出し 72 + 余白 16 + 2 行（46 × 2）+ 下の説明と案内 76 + 余白 8 = 264 より高くして、2 つとも並べて見せる
	constexpr float RESULT_MENU_HEIGHT = 290.0f;

	// 結果のメニューの描く順番（HUD より上）
	constexpr int RESULT_MENU_SORTING_ORDER = 90;
}

GameScene::GameScene()
	: Scene(NAME)
{
}

void GameScene::OnPreload()
{
	PlayerFigure::Preload();
	GameHud::Preload();
	Resources::PreloadAudioClip(GameAudio::GAME_BGM_PATH);
	Resources::PreloadAudioClip(GameAudio::JUMP_SE_PATH);
	Resources::PreloadAudioClip(GameAudio::DAMAGE_SE_PATH);
	Resources::PreloadModel(FallingWeight::MODEL_PATH);
	Resources::PreloadModel(SweepLaser::EMITTER_MODEL_PATH);
	Resources::PreloadAudioClip(GameAudio::WEIGHT_LAND_SE_PATH);
	Resources::PreloadAudioClip(GameAudio::LASER_SE_PATH);
	Resources::PreloadModel(TvScreen::MODEL_PATH);
	Resources::PreloadModel(RollingBall::MODEL_PATH);
	GameDirector::Preload();
	TvIndicator::Preload();
	for (int i = 0; i < static_cast<int>(FRUIT::COUNT); ++i)
	{
		Resources::PreloadTexture(FruitQuiz::GetTexturePath(static_cast<FRUIT>(i)));
	}
	GameAudio::PreloadMenuSounds();
}

void GameScene::OnLoad()
{
	GameLayer::Setup();

	// ---- ライト ----
	GameObject* light = CreateGameObject("Directional Light");
	light->GetTransform()->SetRotation(Quaternion::Euler(55.0f, -30.0f, 0.0f));
	Light* studioLight = light->AddComponent<Light>();

	// ---- 床（3×3 の液晶パネル） ----
	PanelGrid* grid = PanelGrid::Create(*this, GameLayer::STAGE);

	// ---- 番組のテレビ（お題などを映す） ----
	TvScreen* tv = TvScreen::Create(*this, GameLayer::STAGE, Vector3(0.0f, TV_SCREEN_BOTTOM_Y, TV_SCREEN_BOTTOM_Z), TV_SCALE, TV_TILT);

	// ---- プレイヤー ----
	GameObject* player = CreatePlayer(grid);

	// ---- カメラ（プレイヤーの後ろ上から追う 3 人称。ポストエフェクト付き） ----
	GameObject* cameraObject = CreateGameObject("Main Camera");
	Camera* camera = cameraObject->AddComponent<Camera>();
	camera->SetBackgroundColor(Color(STUDIO_COLOR_RED, STUDIO_COLOR_GREEN, STUDIO_COLOR_BLUE));
	ThirdPersonCamera* followCamera = cameraObject->AddComponent<ThirdPersonCamera>(player->GetTransform());
	// 付けた順にかかる（色を整える → 明るいところを光らせる → 色収差 → 四隅を暗く）
	cameraObject->AddComponent<ColorAdjustments>();
	cameraObject->AddComponent<Bloom>();
	ShaderPostEffect* chromaticAberration = cameraObject->AddComponent<ShaderPostEffect>(CHROMATIC_ABERRATION_SHADER_NAME);
	chromaticAberration->SetEnabled(false);
	Vignette* vignette = cameraObject->AddComponent<Vignette>();
	DamageEffect* damageEffect = cameraObject->AddComponent<DamageEffect>(followCamera, chromaticAberration, vignette);

	// ---- HUD・操作説明・ポーズ・結果のメニュー ----
	PlayerHealth* health = player->GetComponent<PlayerHealth>();
	GameHud* hud = GameHud::Create(*this, health->GetMaxHp());
	Transform* hudRoot = hud->GetTransform();

	Text* controlsText = hud->GetGameObject()->AddComponent<Text>("", 20);
	controlsText->SetAnchor(Vector2(0.0f, 0.0f));
	controlsText->SetPivot(Vector2(0.0f, 0.0f));
	controlsText->SetAnchoredPosition(Vector2(20.0f, 14.0f));
	controlsText->SetSize(Vector2(1240.0f, 30.0f));
	controlsText->SetAlignment(TEXT_ALIGNMENT::LEFT);
	controlsText->SetColor(Color::WHITE.WithAlpha(0.7f));
	hud->GetGameObject()->AddComponent<ControlsHint>(controlsText);

	// テレビが画面の外にあるとき、新しいお題が出たら矢印で知らせる（3 人称なので後ろのテレビは見えない）
	TvIndicator::Create(*this, hudRoot, tv, camera);

	PauseMenu* pauseMenu = PauseMenu::Create(*this, hudRoot);
	UIMenu* resultMenu = CreateResultMenu(hudRoot);
	GameAudio::CreateBgm(*this, GameAudio::GAME_BGM_PATH);

	// ---- ギミック ----
	GimmickContext gimmickContext;
	gimmickContext.grid = grid;
	gimmickContext.player = player->GetTransform();
	gimmickContext.playerBody = player->GetComponent<CharacterController>();
	gimmickContext.health = health;
	gimmickContext.camera = followCamera;
	gimmickContext.tv = tv;
	gimmickContext.hud = hud;
	GimmickSpawner* gimmicks = GimmickSpawner::Create(*this, gimmickContext);

	// ---- 進行役 ----
	GameFlowContext context;
	context.health = health;
	context.animation = player->GetComponent<PlayerAnimation>();
	context.grid = grid;
	context.hud = hud;
	context.damageEffect = damageEffect;
	context.pauseMenu = pauseMenu;
	context.resultMenu = resultMenu;
	context.gimmicks = gimmicks;
	GameFlow* flow = CreateGameObject("Game Flow")->AddComponent<GameFlow>(context);

	// ---- スタジオの照明（停電の演出） ----
	StudioLights* lights = CreateGameObject("Studio Lights")->AddComponent<StudioLights>(studioLight, camera, grid, tv);

	// ---- 番組の進行表（いつ何を出すか） ----
	GameDirectorContext directorContext;
	directorContext.flow = flow;
	directorContext.gimmicks = gimmicks;
	directorContext.lights = lights;
	directorContext.tv = tv;
	directorContext.hud = hud;
	directorContext.health = health;
	CreateGameObject("Game Director")->AddComponent<GameDirector>(directorContext);
}

GameObject* GameScene::CreatePlayer(PanelGrid* grid)
{
	GameObject* player = CreateGameObject("Player");
	player->SetLayer(GameLayer::PLAYER);
	player->SetTag("Player");
	player->GetTransform()->SetPosition(grid->GetPanelTop(4));

	CharacterController* characterController = player->AddComponent<CharacterController>();
	characterController->SetRadius(PLAYER_RADIUS);
	characterController->SetHeight(PLAYER_HEIGHT);
	player->AddComponent<PlayerController>();
	player->AddComponent<BlobShadow>(0.5f);
	player->AddComponent<AudioSource>(nullptr, AUDIO_GROUP::SE);

	// 見た目（モデル・アニメーション）。体力の点滅でこの見た目を消したり出したりする
	MeshRenderer* renderer = PlayerFigure::Create(*this, player);
	player->AddComponent<PlayerHealth>(grid, renderer);
	return player;
}

UIMenu* GameScene::CreateResultMenu(Transform* parent)
{
	GameObject* owner = CreateGameObject("Result Menu");
	owner->GetTransform()->SetParent(parent, false);
	UIMenu* menu = owner->AddComponent<UIMenu>();
	menu->SetAnchor(Vector2(0.5f, 0.3f));
	menu->SetSize(Vector2(RESULT_MENU_WIDTH, RESULT_MENU_HEIGHT));
	menu->SetSortingOrder(RESULT_MENU_SORTING_ORDER);
	menu->SetHintText("↑↓・マウス：選択　Enter / A・クリック：決定");
	menu->SetSounds(GameAudio::CreateMenuSounds(owner));

	const int page = menu->AddPage("結果");
	menu->AddItem(page, UIMenu::MakeButton("もう一度", [menu]()
	{
		menu->SetInteractable(false);
		SceneManager::LoadScene(GameScene::NAME, FADE_DURATION);
	}));
	menu->AddItem(page, UIMenu::MakeButton("タイトルへ", [menu]()
	{
		menu->SetInteractable(false);
		SceneManager::LoadScene(TitleScene::NAME, FADE_DURATION);
	}));
	menu->SetEnabled(false);
	return menu;
}
