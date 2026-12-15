#include "Game/Audio/GameAudio.h"

#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

GameObject* GameAudio::CreateBgm(Scene& scene, const char* path)
{
	GameObject* bgm = scene.CreateGameObject("BGM");
	AudioSource* source = bgm->AddComponent<AudioSource>(Resources::LoadAudioClip(path), AUDIO_GROUP::BGM);
	source->SetLoop(true);
	source->SetPlayOnStart(true);
	return bgm;
}

UIMenuSounds GameAudio::CreateMenuSounds(GameObject* owner)
{
	UIMenuSounds sounds;
	sounds.source = owner->AddComponent<AudioSource>(nullptr, AUDIO_GROUP::SE);
	sounds.move = Resources::LoadAudioClip(CURSOR_SE_PATH);
	sounds.submit = Resources::LoadAudioClip(SUBMIT_SE_PATH);
	sounds.cancel = Resources::LoadAudioClip(CANCEL_SE_PATH);
	return sounds;
}

void GameAudio::PreloadMenuSounds()
{
	Resources::PreloadAudioClip(CURSOR_SE_PATH);
	Resources::PreloadAudioClip(SUBMIT_SE_PATH);
	Resources::PreloadAudioClip(CANCEL_SE_PATH);
}
