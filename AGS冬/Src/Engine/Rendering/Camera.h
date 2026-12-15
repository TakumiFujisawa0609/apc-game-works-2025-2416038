#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Scene/Component.h"

struct RenderView;

// カメラ（Unity の Camera 相当）
// 最初に有効になったカメラが Camera::GetMain() になる。
class Camera : public Component
{
public:
	// 既定の縦の画角（度）
	static constexpr float DEFAULT_FIELD_OF_VIEW = 60.0f;

	// 既定の Near クリップ距離
	static constexpr float VIEW_NEAR = 0.1f;

	// 既定の Far クリップ距離
	static constexpr float VIEW_FAR = 500.0f;

	Camera();
	~Camera() override;

	const char* GetTypeName() const override;
	void OnEnable() override;
	void OnDisable() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// メインカメラ（無ければ nullptr）
	/// </summary>
	/// <returns>メインカメラ（無ければ nullptr）</returns>
	static Camera* GetMain();

	/// <summary>
	/// DxLib にカメラの位置・向き・画角を設定する（Scene::Render が呼ぶ）
	/// </summary>
	void Apply() const;

	/// <summary>
	/// 描画に使うカメラの情報を作る（Apply の後に呼ぶ。DxLib に設定した行列から視錐台を作る）
	/// </summary>
	/// <returns>カメラの情報</returns>
	RenderView CreateRenderView() const;

	/// <summary>
	/// 縦の画角（度）
	/// </summary>
	/// <returns>縦の画角（度）</returns>
	float GetFieldOfView() const;

	/// <summary>
	/// 縦の画角（度）を設定する
	/// </summary>
	/// <param name="fieldOfView">画角</param>
	void SetFieldOfView(float fieldOfView);

	/// <summary>
	/// Near / Far クリップ距離を設定する
	/// </summary>
	/// <param name="nearClip">Near</param>
	/// <param name="farClip">Far</param>
	void SetClipPlanes(float nearClip, float farClip);

	/// <summary>
	/// 背景色（何も描かれていない所の色。Unity の Camera.backgroundColor）
	/// </summary>
	/// <returns>背景色</returns>
	Color GetBackgroundColor() const;

	/// <summary>
	/// 背景色を設定する
	/// </summary>
	/// <param name="color">背景色</param>
	void SetBackgroundColor(const Color& color);

private:
	static Camera* main_;

	float fieldOfView_ = DEFAULT_FIELD_OF_VIEW;
	float nearClip_ = VIEW_NEAR;
	float farClip_ = VIEW_FAR;
	Color backgroundColor_ = Color(150.0f / 255.0f, 195.0f / 255.0f, 235.0f / 255.0f);	// 既定は空色
};
