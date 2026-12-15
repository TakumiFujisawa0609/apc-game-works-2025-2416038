#include "Engine/Rendering/Graphics.h"

#include "Engine/Core/Time.h"
#include "Engine/Rendering/Light.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/Shader.h"

ConstantBuffer Graphics::frameBuffer_;
ConstantBuffer Graphics::objectBuffer_;
std::unique_ptr<Material> Graphics::blitMaterial_;
int Graphics::whiteTexture_ = -1;
int Graphics::drawCallCount_ = 0;

namespace
{
	// 白い画像の大きさ
	constexpr int WHITE_TEXTURE_SIZE = 4;

	// FrameBuffer（b4）の中身。Common.hlsli の FrameBuffer と同じ並び
	struct FrameData
	{
		MATRIX view;
		MATRIX projection;
		MATRIX viewProjection;
		FLOAT4 cameraPosition;	// xyz: カメラの位置
		FLOAT4 lightDirection;	// xyz: 光の進む向き
		FLOAT4 lightColor;		// rgb: 光の色 × 強さ
		FLOAT4 ambientColor;	// rgb: 環境光
		FLOAT4 time;			// x: 経過時間 y: deltaTime z: timeScale の影響を受けない経過時間
		FLOAT4 screenSize;		// xy: 描画先の大きさ zw: 1 / 大きさ
	};

	// ObjectBuffer（b5）の中身。Common.hlsli の ObjectBuffer と同じ並び
	struct ObjectData
	{
		MATRIX objectToWorld;
		MATRIX normalMatrix;	// 法線用（逆行列の転置）
		FLOAT4 mainTexTexelSize;	// x: 1 / 幅 y: 1 / 高さ z: 幅 w: 高さ
	};

	/// <summary>
	/// FLOAT4 を作る
	/// </summary>
	/// <param name="x">x</param>
	/// <param name="y">y</param>
	/// <param name="z">z</param>
	/// <param name="w">w</param>
	/// <returns>FLOAT4</returns>
	FLOAT4 MakeFloat4(float x, float y, float z, float w)
	{
		FLOAT4 value;
		value.x = x;
		value.y = y;
		value.z = z;
		value.w = w;
		return value;
	}

	/// <summary>
	/// 画面全体を覆う四角形（座標はクリップ空間。PostEffectVS.hlsl がそのまま出力する）
	/// </summary>
	/// <param name="outVertices">6 頂点</param>
	void BuildFullscreenQuad(VERTEX3DSHADER (&outVertices)[6])
	{
		struct Corner
		{
			float x, y, u, v;
		};
		const Corner corners[6] =
		{
			{ -1.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f }, { 1.0f, -1.0f, 1.0f, 1.0f },
			{ -1.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, -1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, 0.0f, 1.0f },
		};
		for (int i = 0; i < 6; ++i)
		{
			outVertices[i] = {};
			outVertices[i].pos = VGet(corners[i].x, corners[i].y, 0.0f);
			outVertices[i].norm = VGet(0.0f, 0.0f, -1.0f);
			outVertices[i].dif = GetColorU8(255, 255, 255, 255);
			outVertices[i].spc = GetColorU8(0, 0, 0, 0);
			outVertices[i].u = corners[i].u;
			outVertices[i].v = corners[i].v;
		}
	}
}

bool Graphics::Initialize()
{
	bool isSucceeded = frameBuffer_.Create(sizeof(FrameData));
	isSucceeded = objectBuffer_.Create(sizeof(ObjectData)) && isSucceeded;

	// テクスチャを設定していないときに使う白い画像
	whiteTexture_ = MakeScreen(WHITE_TEXTURE_SIZE, WHITE_TEXTURE_SIZE, TRUE);
	if (whiteTexture_ != -1)
	{
		FillGraph(whiteTexture_, 255, 255, 255, 255);
	}
	SetDrawScreen(DX_SCREEN_BACK);

	blitMaterial_ = std::make_unique<Material>(Shader::FindPostEffect(Shader::BLIT));
	Shader::GetErrorShader();

	return isSucceeded && whiteTexture_ != -1;
}

void Graphics::Finalize()
{
	blitMaterial_.reset();
	frameBuffer_.Release();
	objectBuffer_.Release();
	if (whiteTexture_ != -1)
	{
		DeleteGraph(whiteTexture_);
		whiteTexture_ = -1;
	}
}

void Graphics::SetupFrame()
{
	drawCallCount_ = 0;
	FrameData* data = static_cast<FrameData*>(frameBuffer_.GetData());
	if (data == nullptr)
	{
		return;
	}

	data->view = GetCameraViewMatrix();
	data->projection = GetCameraProjectionMatrix();
	data->viewProjection = MMult(data->view, data->projection);

	const VECTOR cameraPosition = GetCameraPosition();
	data->cameraPosition = MakeFloat4(cameraPosition.x, cameraPosition.y, cameraPosition.z, 1.0f);

	const Vector3 lightDirection = Light::GetMainDirection();
	const Color lightColor = Light::GetMainLightColor();
	const Color ambientColor = Light::GetMainAmbientColor();
	data->lightDirection = MakeFloat4(lightDirection.x, lightDirection.y, lightDirection.z, 0.0f);
	data->lightColor = MakeFloat4(lightColor.r, lightColor.g, lightColor.b, 1.0f);
	data->ambientColor = MakeFloat4(ambientColor.r, ambientColor.g, ambientColor.b, 1.0f);
	data->time = MakeFloat4(Time::GetTime(), Time::GetDeltaTime(), Time::GetUnscaledTime(), 0.0f);

	int width = 1;
	int height = 1;
	GetDrawScreenSize(&width, &height);
	data->screenSize = MakeFloat4(static_cast<float>(width), static_cast<float>(height), 1.0f / width, 1.0f / height);
	frameBuffer_.Update();
}

void Graphics::DrawMesh(const Mesh& mesh, int subMeshIndex, const Material& material, const MATRIX& objectToWorld)
{
	SetObject(objectToWorld, -1);
	frameBuffer_.Bind(FRAME_BUFFER_SLOT);
	objectBuffer_.Bind(OBJECT_BUFFER_SLOT);
	const int textureSlotEnd = material.Apply();
	ApplyRenderState(material.GetRenderState());

	mesh.Draw(subMeshIndex);
	++drawCallCount_;

	ResetRenderState(textureSlotEnd);
}

void Graphics::Blit(int source, int destination)
{
	if (blitMaterial_ != nullptr)
	{
		Blit(source, destination, *blitMaterial_);
	}
}

void Graphics::Blit(int source, int destination, const Material& material)
{
	SetDrawScreen(destination);

	SetObject(MGetIdent(), source);
	frameBuffer_.Bind(FRAME_BUFFER_SLOT);
	objectBuffer_.Bind(OBJECT_BUFFER_SLOT);
	int textureSlotEnd = material.Apply();

	// 元の画像を _MainTex に入れる（シェーダーに _MainTex が無ければ 0 番）
	const int mainSlot = material.GetActiveShader()->FindTextureSlot(Material::MAIN_TEXTURE);
	const int slot = mainSlot >= 0 ? mainSlot : 0;
	SetUseTextureToShader(slot, source);
	textureSlotEnd = slot + 1 > textureSlotEnd ? slot + 1 : textureSlotEnd;

	// 画面全体の加工なので、前後関係と面の向きは見ない。範囲外は端の色をのばす
	RenderState state = material.GetRenderState();
	state.isZTest = false;
	state.isZWrite = false;
	state.cullMode = CULL_MODE::OFF;
	state.wrapMode = TEXTURE_WRAP_MODE::CLAMP;
	ApplyRenderState(state);

	VERTEX3DSHADER vertices[6];
	BuildFullscreenQuad(vertices);
	DrawPolygon3DToShader(vertices, 2);
	++drawCallCount_;

	ResetRenderState(textureSlotEnd);
}

int Graphics::GetWhiteTexture()
{
	return whiteTexture_;
}

int Graphics::GetDrawCallCount()
{
	return drawCallCount_;
}

MATRIX Graphics::MakeMatrix(const Vector3& axisX, const Vector3& axisY, const Vector3& axisZ, const Vector3& position)
{
	// DxLib は「行ベクトル × 行列」なので、軸を行に並べる
	MATRIX matrix = MGetIdent();
	const Vector3 axes[3] = { axisX, axisY, axisZ };
	for (int row = 0; row < 3; ++row)
	{
		matrix.m[row][0] = axes[row].x;
		matrix.m[row][1] = axes[row].y;
		matrix.m[row][2] = axes[row].z;
		matrix.m[row][3] = 0.0f;
	}
	matrix.m[3][0] = position.x;
	matrix.m[3][1] = position.y;
	matrix.m[3][2] = position.z;
	matrix.m[3][3] = 1.0f;
	return matrix;
}

MATRIX Graphics::MakeMatrix(const Vector3& position, const Quaternion& rotation, const Vector3& scale)
{
	return MakeMatrix(
		rotation * (Vector3::RIGHT * scale.x),
		rotation * (Vector3::UP * scale.y),
		rotation * (Vector3::FORWARD * scale.z),
		position);
}

void Graphics::SetObject(const MATRIX& objectToWorld, int texelSourceGraph)
{
	ObjectData* data = static_cast<ObjectData*>(objectBuffer_.GetData());
	if (data == nullptr)
	{
		return;
	}
	data->objectToWorld = objectToWorld;
	// 拡大率が軸ごとに違っても法線が正しい向きになるよう、逆行列の転置を使う（大きさ 0 の軸があると逆行列が無いので、そのまま使う）
	MATRIX inverse;
	data->normalMatrix = CreateInverseMatrix(&inverse, &objectToWorld) == 0 ? MTranspose(inverse) : objectToWorld;

	data->mainTexTexelSize = MakeFloat4(0.0f, 0.0f, 0.0f, 0.0f);
	if (texelSourceGraph != -1)
	{
		int width = 0;
		int height = 0;
		GetGraphSize(texelSourceGraph, &width, &height);
		if (width > 0 && height > 0)
		{
			data->mainTexTexelSize = MakeFloat4(1.0f / width, 1.0f / height, static_cast<float>(width), static_cast<float>(height));
		}
	}
	objectBuffer_.Update();
}

void Graphics::ApplyRenderState(const RenderState& state)
{
	SetUseZBuffer3D(state.isZTest ? TRUE : FALSE);
	SetWriteZBuffer3D(state.isZWrite ? TRUE : FALSE);

	// DxLib の表は時計回りなので、裏面（反時計回り）を消すのは DX_CULLING_LEFT
	switch (state.cullMode)
	{
	case CULL_MODE::BACK:
		SetUseBackCulling(DX_CULLING_LEFT);
		break;
	case CULL_MODE::FRONT:
		SetUseBackCulling(DX_CULLING_RIGHT);
		break;
	case CULL_MODE::OFF:
		SetUseBackCulling(DX_CULLING_NONE);
		break;
	}

	switch (state.blendMode)
	{
	case BLEND_MODE::NO_BLEND:
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		break;
	case BLEND_MODE::ALPHA:
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		break;
	case BLEND_MODE::ADDITIVE:
		SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
		break;
	case BLEND_MODE::MULTIPLY:
		SetDrawBlendMode(DX_BLENDMODE_MUL, 255);
		break;
	}

	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetTextureAddressMode(state.wrapMode == TEXTURE_WRAP_MODE::CLAMP ? DX_TEXADDRESS_CLAMP : DX_TEXADDRESS_WRAP);
}

void Graphics::ResetRenderState(int textureSlotEnd)
{
	for (int slot = 0; slot < textureSlotEnd; ++slot)
	{
		SetUseTextureToShader(slot, -1);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);
	SetUseBackCulling(FALSE);
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetTextureAddressMode(DX_TEXADDRESS_CLAMP);
}
