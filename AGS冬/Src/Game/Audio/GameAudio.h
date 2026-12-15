#pragma once

#include "Engine/UI/UIMenu.h"

class GameObject;
class Scene;

// ゲームで使う音のパスと、よく使う組み立て
class GameAudio
{
public:
	// BGM（今は SampleGame の仮の曲。差し替えるときはファイルを置き換えるだけでよい）
	static constexpr const char* TITLE_BGM_PATH = "Resource/Audio/BGM/Title.wav";
	static constexpr const char* GAME_BGM_PATH = "Resource/Audio/BGM/Field.wav";

	// メニューの効果音（SampleGame の仮の音）
	static constexpr const char* CURSOR_SE_PATH = "Resource/Audio/SE/Cursor.wav";
	static constexpr const char* SUBMIT_SE_PATH = "Resource/Audio/SE/Submit.wav";
	static constexpr const char* CANCEL_SE_PATH = "Resource/Audio/SE/Cancel.wav";

	// ゲームの効果音（旧版の 9STEP の音）
	static constexpr const char* JUMP_SE_PATH = "Resource/Audio/Jump.wav";
	static constexpr const char* DAMAGE_SE_PATH = "Resource/Audio/LaserHit.wav";
	static constexpr const char* WEIGHT_LAND_SE_PATH = "Resource/Audio/WeightLand.wav";
	static constexpr const char* LASER_SE_PATH = "Resource/Audio/Laser.wav";
	static constexpr const char* FOOTSTEP_SE_PATH = "Resource/Audio/Footstep.wav";

	/// <summary>
	/// BGM を流すオブジェクトを作る（シーンが始まると流れ、シーンを抜けると止まる）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="path">BGM のパス</param>
	/// <returns>作ったオブジェクト</returns>
	static GameObject* CreateBgm(Scene& scene, const char* path);

	/// <summary>
	/// メニューの効果音を用意する（オブジェクトに効果音用の AudioSource を付ける）
	/// </summary>
	/// <param name="owner">付けるオブジェクト</param>
	/// <returns>メニューの効果音</returns>
	static UIMenuSounds CreateMenuSounds(GameObject* owner);

	/// <summary>
	/// メニューの効果音を先読みする（シーンの OnPreload で呼ぶ）
	/// </summary>
	static void PreloadMenuSounds();
};
