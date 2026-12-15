#include "Engine/Animation/AnimationClip.h"

#include <DxLib.h>
#include "Engine/Core/TextEncoding.h"

AnimationClip::AnimationClip()
{
}

AnimationClip::~AnimationClip()
{
	if (handle_ != -1)
	{
		MV1DeleteModel(handle_);
	}
}

bool AnimationClip::Load(const std::string& path)
{
	path_ = path;
	handle_ = MV1LoadModel(TextEncoding::Utf8ToWide(path).c_str());
	if (handle_ == -1)
	{
		return false;
	}
	animationCount_ = MV1GetAnimNum(handle_);
	return animationCount_ > 0;
}

const std::string& AnimationClip::GetPath() const
{
	return path_;
}

int AnimationClip::GetHandle() const
{
	return handle_;
}

int AnimationClip::GetAnimationCount() const
{
	return animationCount_;
}

float AnimationClip::GetLength(int index) const
{
	if (handle_ == -1 || index < 0 || index >= animationCount_)
	{
		return 0.0f;
	}
	return MV1GetAnimTotalTime(handle_, index);
}
