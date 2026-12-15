#pragma once

#include <string>
#include <vector>
#include "Engine/Math/Color.h"
#include "Engine/Rendering/Mesh.h"

// ファイルから読み込んだモデル（Unity でモデルファイルを読み込んだときにできる Mesh とマテリアル情報相当）
// DxLib でモデルを読み、参照用メッシュから頂点・三角形を取り出して Mesh にする。
// 三角形はマテリアルごとのサブメッシュに分ける（サブメッシュ i はモデルのマテリアル i）。
// テクスチャは DxLib のモデルが持っているので、このオブジェクトが生きている間だけ使える。
// メッシュは読み込んだときの姿勢。アニメーションさせるときは同じ GameObject に Animator を付ける
// （Animator がこのモデルを複製して動かし、形を Mesh に写す）。
class Model
{
public:
	Model();
	~Model();

	Model(const Model&) = delete;
	Model& operator=(const Model&) = delete;

	/// <summary>
	/// 読み込む（Resources::LoadModel から呼ぶ）
	/// </summary>
	/// <param name="path">モデルのパス（mv1 / x / mqo / pmx / fbx など DxLib が読めるもの）</param>
	/// <returns>読み込めたら true</returns>
	bool Load(const std::string& path);

	/// <summary>
	/// 読み込みを始める（非同期の読み込み中に呼ぶと、ファイルを読むのは裏で進む）
	/// この後 FinishLoad を呼ぶまで、メッシュとマテリアルの情報は空。
	/// </summary>
	/// <param name="path">モデルのパス</param>
	/// <returns>始められたら true</returns>
	bool BeginLoad(const std::string& path);

	/// <summary>
	/// 読み込んだモデルからメッシュとマテリアルの情報を取り出す（ファイルを読み終える前に呼ぶと、読み終えるまで待つ）
	/// </summary>
	/// <returns>取り出せたら true</returns>
	bool FinishLoad();

	/// <summary>
	/// パス
	/// </summary>
	/// <returns>パス</returns>
	const std::string& GetPath() const;

	/// <summary>
	/// メッシュ
	/// </summary>
	/// <returns>メッシュ</returns>
	const Mesh& GetMesh() const;

	/// <summary>
	/// マテリアルの数（= サブメッシュの数）
	/// </summary>
	/// <returns>マテリアルの数（= サブメッシュの数）</returns>
	int GetMaterialCount() const;

	/// <summary>
	/// マテリアルの拡散色
	/// </summary>
	/// <param name="index">番号</param>
	/// <returns>マテリアルの拡散色</returns>
	Color GetMaterialColor(int index) const;

	/// <summary>
	/// マテリアルのテクスチャ（無ければ -1）
	/// </summary>
	/// <param name="index">番号</param>
	/// <returns>マテリアルのテクスチャ（無ければ -1）</returns>
	int GetMaterialTexture(int index) const;

	/// <summary>
	/// マテリアルの名前（モデルを作ったツールで付けた名前。特定のマテリアルだけ設定を変えたいときに探す）
	/// </summary>
	/// <param name="index">番号</param>
	/// <returns>名前（UTF-8。無ければ空）</returns>
	std::string GetMaterialName(int index) const;

	/// <summary>
	/// アニメーションの数
	/// </summary>
	/// <returns>アニメーションの数</returns>
	int GetAnimationCount() const;

	/// <summary>
	/// アニメーションの名前
	/// </summary>
	/// <param name="index">番号</param>
	/// <returns>アニメーションの名前</returns>
	const std::string& GetAnimationName(int index) const;

	/// <summary>
	/// 名前でアニメーションを探す
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>番号（見つからなければ -1）</returns>
	int FindAnimation(const std::string& name) const;

	/// <summary>
	/// DxLib のモデルハンドル（アニメーションなどを直接扱いたいとき用。共有なので消さないこと）
	/// </summary>
	/// <returns>DxLib のモデルハンドル（アニメーションなどを直接扱いたいとき用。共有なので消さないこと）</returns>
	int GetHandle() const;

private:
	std::string path_;
	int handle_ = -1;
	Mesh mesh_;
	std::vector<Color> materialColors_;
	std::vector<int> materialTextures_;
	std::vector<std::string> animationNames_;
};
