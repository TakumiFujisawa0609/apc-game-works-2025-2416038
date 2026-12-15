#include "Engine/Audio/AudioClip.h"

#include <DxLib.h>
#include "Engine/Core/TextEncoding.h"

AudioClip::~AudioClip()
{
	if (handle_ != -1)
	{
		DeleteSoundMem(handle_);
	}
}

bool AudioClip::Load(const std::string& path)
{
	handle_ = LoadSoundMem(TextEncoding::Utf8ToWide(path).c_str(), BUFFER_COUNT);
	path_ = path;
	return handle_ != -1;
}

int AudioClip::GetHandle() const
{
	return handle_;
}

const std::string& AudioClip::GetPath() const
{
	return path_;
}
