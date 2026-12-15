#include "Engine/Animation/Animator.h"

#include <algorithm>
#include <cmath>
#include <DxLib.h>
#include "Engine/Animation/AnimationClip.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Scene/GameObject.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Animator::Animator()
{
}

Animator::~Animator()
{
	Release();
}

const char* Animator::GetTypeName() const
{
	return "Animator";
}

void Animator::Start()
{
	Bind();
}

void Animator::Update()
{
	if (!Bind())
	{
		return;
	}
	if (!isPaused_)
	{
		Advance(Time::GetDeltaTime());
	}
	if (isPoseDirty_)
	{
		ApplyPose();
	}
}

void Animator::OnDestroy()
{
	Release();
}

void Animator::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	if (model_ == nullptr)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "同じ GameObject に、モデルを読み込んだ MeshRenderer が必要です");
		return;
	}
	if (GetClipCount() == 0)
	{
		ImGui::TextDisabled("アニメーションがありません");
		return;
	}

	// アニメーションを選ぶ
	const std::string currentName = current_.clipIndex >= 0 ? GetCurrentClipName() : "(止めている)";
	if (ImGui::BeginCombo("アニメーション", currentName.c_str()))
	{
		for (int i = 0; i < GetClipCount(); ++i)
		{
			const std::string label = std::to_string(i) + ": " + GetClipName(i);
			if (ImGui::Selectable(label.c_str(), i == current_.clipIndex))
			{
				Play(i);
			}
		}
		ImGui::EndCombo();
	}
	if (ImGui::Button("止める"))
	{
		Stop();
	}
	ImGui::SameLine();
	if (ImGui::Button("最初から"))
	{
		SetTime(0.0f);
		isFinished_ = false;
	}
	ImGui::SameLine();
	ImGui::Checkbox("一時停止", &isPaused_);
	ImGui::SameLine();
	bool isLoop = IsLoop();
	if (ImGui::Checkbox("くり返す", &isLoop))
	{
		SetLoop(isLoop);
	}

	// 再生位置（動かすとその姿勢になる）
	float time = GetTime();
	if (ImGui::SliderFloat("再生位置（秒）", &time, 0.0f, (std::max)(GetLength(), 0.001f), "%.2f"))
	{
		SetTime(time);
	}
	ImGui::DragFloat("速さ", &speed_, 0.01f, -4.0f, 4.0f, "%.2f");
	if (ImGui::DragFloat("1 秒のコマ数", &frameRate_, 0.5f, 1.0f, 240.0f, "%.1f"))
	{
		SetFrameRate(frameRate_);
	}
	ImGui::Text("長さ %.2f 秒（%.0f コマ）%s", GetLength(), current_.length, isFinished_ ? " / 終わり" : "");
	if (previous_.attachIndex != -1)
	{
		ImGui::Text("切り替え中 %.0f%%", fadeTime_ > 0.0f ? fadeElapsed_ / fadeTime_ * 100.0f : 100.0f);
	}
	ImGui::TextDisabled("頂点 %d（CPU で計算）", static_cast<int>(vertices_.size()));
#endif
}

bool Animator::AddClip(const std::string& clipName, const std::string& path, bool isLoop)
{
	const AnimationClip* source = Resources::LoadAnimationClip(path);
	if (source == nullptr)
	{
		return false;
	}
	Clip clip;
	clip.name = clipName;
	clip.source = source;
	clip.animationIndex = 0;
	clip.isLoop = isLoop;
	addedClips_.push_back(clip);

	// 準備済みなら後ろに足す（モデルのクリップが先なので、今までの番号は変わらない）
	if (model_ != nullptr)
	{
		clips_.push_back(clip);
	}
	return true;
}

bool Animator::HasClip(const std::string& clipName) const
{
	if (FindClip(clipName) >= 0)
	{
		return true;
	}
	return std::any_of(addedClips_.begin(), addedClips_.end(), [&clipName](const Clip& clip) { return clip.name == clipName; });
}

bool Animator::Play(const std::string& clipName, float fadeTime)
{
	if (model_ == nullptr)
	{
		// モデルの準備ができたら再生する
		pendingClipName_ = clipName;
		pendingClipIndex_ = -1;
		return true;
	}
	const int clipIndex = FindClip(clipName);
	if (clipIndex < 0)
	{
		Debug::LogWarning("アニメーションが見つかりません: " + clipName);
		return false;
	}
	return Play(clipIndex, fadeTime);
}

bool Animator::Play(int clipIndex, float fadeTime)
{
	if (model_ == nullptr)
	{
		pendingClipName_.clear();
		pendingClipIndex_ = clipIndex;
		return true;
	}
	if (clipIndex < 0 || clipIndex >= GetClipCount())
	{
		return false;
	}
	if (clipIndex == current_.clipIndex && !isFinished_)
	{
		return true;
	}

	// クロスフェードするなら今のものを「前」に回し、しないなら外す
	Detach(previous_);
	if (fadeTime > 0.0f && current_.attachIndex != -1)
	{
		previous_ = current_;
		current_ = Layer();
	}
	else
	{
		Detach(current_);
	}

	// 別ファイルのアニメーションは、骨（フレーム）を名前で対応させて付ける
	const Clip& clip = clips_[clipIndex];
	const int sourceHandle = clip.source != nullptr ? clip.source->GetHandle() : -1;
	current_.attachIndex = MV1AttachAnim(modelHandle_, clip.animationIndex, sourceHandle, sourceHandle != -1 ? TRUE : FALSE);
	if (current_.attachIndex == -1)
	{
		Debug::LogWarning("アニメーションを付けられませんでした: " + GetClipName(clipIndex));
		return false;
	}
	current_.clipIndex = clipIndex;
	current_.time = 0.0f;
	current_.length = MV1GetAttachAnimTotalTime(modelHandle_, current_.attachIndex);
	fadeTime_ = previous_.attachIndex != -1 ? fadeTime : 0.0f;
	fadeElapsed_ = 0.0f;
	isFinished_ = false;
	isPoseDirty_ = true;
	return true;
}

void Animator::Stop()
{
	Detach(previous_);
	Detach(current_);
	isFinished_ = false;
	isPoseDirty_ = true;
}

int Animator::GetClipCount() const
{
	return static_cast<int>(clips_.size());
}

std::string Animator::GetClipName(int clipIndex) const
{
	if (clipIndex < 0 || clipIndex >= GetClipCount())
	{
		return std::string();
	}
	return clips_[clipIndex].name;
}

int Animator::GetCurrentClip() const
{
	return current_.clipIndex;
}

std::string Animator::GetCurrentClipName() const
{
	return GetClipName(current_.clipIndex);
}

float Animator::GetTime() const
{
	return current_.time / frameRate_;
}

void Animator::SetTime(float time)
{
	current_.time = (std::clamp)(time * frameRate_, 0.0f, current_.length);
	isPoseDirty_ = true;
}

float Animator::GetLength() const
{
	return current_.length / frameRate_;
}

bool Animator::IsFinished() const
{
	return isFinished_;
}

void Animator::SetSpeed(float speed)
{
	speed_ = speed;
}

float Animator::GetSpeed() const
{
	return speed_;
}

void Animator::SetLoop(bool isLoop)
{
	if (current_.clipIndex >= 0 && current_.clipIndex < GetClipCount())
	{
		clips_[current_.clipIndex].isLoop = isLoop;
	}
}

bool Animator::IsLoop() const
{
	return IsClipLoop(current_.clipIndex);
}

void Animator::SetPaused(bool isPaused)
{
	isPaused_ = isPaused;
}

bool Animator::IsPaused() const
{
	return isPaused_;
}

void Animator::SetFrameRate(float frameRate)
{
	frameRate_ = (std::max)(frameRate, 0.001f);
}

const Mesh* Animator::GetMesh() const
{
	return hasPose_ ? &mesh_ : nullptr;
}

bool Animator::Bind()
{
	const MeshRenderer* renderer = GetComponent<MeshRenderer>();
	const Model* model = renderer != nullptr ? renderer->GetModel() : nullptr;
	if (model == model_ && (model_ == nullptr || modelHandle_ != -1))
	{
		return modelHandle_ != -1;
	}

	Release();
	if (model == nullptr)
	{
		return false;
	}

	// 動かす用にモデルを複製する（形などの元データは共有される）
	modelHandle_ = MV1DuplicateModel(model->GetHandle());
	if (modelHandle_ == -1)
	{
		Debug::LogError("アニメーション用にモデルを複製できませんでした: " + model->GetPath());
		return false;
	}
	model_ = model;
	MV1SetupReferenceMesh(modelHandle_, -1, TRUE);
	RebuildClips();

	// 頂点の UV・色と三角形は元のメッシュと同じ。位置と法線だけ毎回書き換える
	const Mesh& source = model->GetMesh();
	vertices_ = source.GetVertices();
	mesh_.Clear();
	mesh_.SetVertices(vertices_);
	mesh_.SetSubMeshCount(source.GetSubMeshCount());
	for (int i = 0; i < source.GetSubMeshCount(); ++i)
	{
		mesh_.SetIndices(source.GetIndices(i), i);
	}
	hasPose_ = false;
	isPoseDirty_ = true;

	// 準備前に頼まれていたものを再生する（無ければ最初のアニメーション）
	if (!pendingClipName_.empty())
	{
		Play(pendingClipName_, 0.0f);
	}
	else if (pendingClipIndex_ >= 0)
	{
		Play(pendingClipIndex_, 0.0f);
	}
	else if (GetClipCount() > 0)
	{
		Play(0, 0.0f);
	}
	pendingClipName_.clear();
	pendingClipIndex_ = -1;
	return true;
}

void Animator::Release()
{
	if (modelHandle_ != -1)
	{
		// モデルを消すと、付けていたアニメーションと参照用メッシュも消える
		MV1DeleteModel(modelHandle_);
		modelHandle_ = -1;
	}
	model_ = nullptr;
	current_ = Layer();
	clips_.clear();
	previous_ = Layer();
	hasPose_ = false;
	mesh_.Clear();
	vertices_.clear();
}

void Animator::Advance(float deltaTime)
{
	if (current_.attachIndex == -1)
	{
		return;
	}
	const float frames = deltaTime * speed_ * frameRate_;
	if (frames != 0.0f)
	{
		isFinished_ = AdvanceLayer(current_, frames, IsClipLoop(current_.clipIndex)) || isFinished_;
		if (previous_.attachIndex != -1)
		{
			AdvanceLayer(previous_, frames, IsClipLoop(previous_.clipIndex));
		}
		isPoseDirty_ = true;
	}

	// クロスフェード（前のものの割合を減らし、終わったら外す）
	if (previous_.attachIndex != -1)
	{
		fadeElapsed_ += deltaTime;
		if (fadeElapsed_ >= fadeTime_)
		{
			Detach(previous_);
		}
		isPoseDirty_ = true;
	}
}

bool Animator::AdvanceLayer(Layer& layer, float frames, bool isLoop)
{
	layer.time += frames;
	if (layer.length <= 0.0f)
	{
		layer.time = 0.0f;
		return !isLoop;
	}
	if (isLoop)
	{
		layer.time = std::fmod(layer.time, layer.length);
		if (layer.time < 0.0f)
		{
			layer.time += layer.length;
		}
		return false;
	}
	const bool isEnd = layer.time >= layer.length || layer.time <= 0.0f;
	layer.time = (std::clamp)(layer.time, 0.0f, layer.length);
	return isEnd;
}

void Animator::ApplyPose()
{
	isPoseDirty_ = false;
	if (modelHandle_ == -1)
	{
		return;
	}

	// アニメーションの再生位置と混ぜる割合
	const float blend = previous_.attachIndex != -1 && fadeTime_ > 0.0f ? (std::clamp)(fadeElapsed_ / fadeTime_, 0.0f, 1.0f) : 1.0f;
	if (current_.attachIndex != -1)
	{
		MV1SetAttachAnimTime(modelHandle_, current_.attachIndex, current_.time);
		MV1SetAttachAnimBlendRate(modelHandle_, current_.attachIndex, blend);
	}
	if (previous_.attachIndex != -1)
	{
		MV1SetAttachAnimTime(modelHandle_, previous_.attachIndex, previous_.time);
		MV1SetAttachAnimBlendRate(modelHandle_, previous_.attachIndex, 1.0f - blend);
	}

	// 姿勢を反映した形を取り出して、位置と法線を写す
	MV1RefreshReferenceMesh(modelHandle_, -1, TRUE);
	const MV1_REF_POLYGONLIST reference = MV1GetReferenceMesh(modelHandle_, -1, TRUE);
	if (reference.VertexNum != static_cast<int>(vertices_.size()))
	{
		if (hasPose_ || vertices_.empty())
		{
			return;
		}
		Debug::LogError("アニメーションの形を写せませんでした（頂点の数が違います）: " + model_->GetPath());
		vertices_.clear();
		return;
	}
	for (int i = 0; i < reference.VertexNum; ++i)
	{
		const MV1_REF_VERTEX& source = reference.Vertexs[i];
		vertices_[i].position = Vector3(source.Position.x, source.Position.y, source.Position.z);
		vertices_[i].normal = Vector3(source.Normal.x, source.Normal.y, source.Normal.z);
	}
	mesh_.SetVertices(vertices_);
	hasPose_ = true;
}

void Animator::Detach(Layer& layer)
{
	if (layer.attachIndex != -1 && modelHandle_ != -1)
	{
		MV1DetachAnim(modelHandle_, layer.attachIndex);
	}
	layer = Layer();
}

int Animator::FindClip(const std::string& clipName) const
{
	for (int i = 0; i < GetClipCount(); ++i)
	{
		if (clips_[i].name == clipName)
		{
			return i;
		}
	}
	return -1;
}

void Animator::RebuildClips()
{
	clips_.clear();
	if (model_ != nullptr)
	{
		for (int i = 0; i < model_->GetAnimationCount(); ++i)
		{
			Clip clip;
			clip.name = model_->GetAnimationName(i);
			clip.animationIndex = i;
			clips_.push_back(clip);
		}
	}
	clips_.insert(clips_.end(), addedClips_.begin(), addedClips_.end());
}

bool Animator::IsClipLoop(int clipIndex) const
{
	if (clipIndex < 0 || clipIndex >= GetClipCount())
	{
		return true;
	}
	return clips_[clipIndex].isLoop;
}
