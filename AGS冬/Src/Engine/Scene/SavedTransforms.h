#pragma once

#include <string>

class GameObject;
class Scene;

// 実行中にインスペクタで動かした Transform を、シーンごとの JSON に保存して、次にシーンを読み込んだときに戻す
// シーンはコードで組み立てるので、OnLoad が終わった後（Start の前）に、保存した値で上書きする。
// オブジェクトは「親から順の名前と、同じ名前の兄弟の中で何番目か」の道筋で見分ける。
// そのため、名前や親子関係をコードで変えると、保存した値は当たらなくなる（読み込み時に警告を出す）。
// 注意：Awake や作る関数の中で位置を覚える部品は、上書きの前の値を覚えてしまう。
//       そういう部品は、使うときに Transform から求めるか、Start で覚え直す。
class SavedTransforms
{
public:
	/// <summary>
	/// 保存した値をシーンに当てる（SceneManager が OnLoad の後に呼ぶ）
	/// </summary>
	/// <param name="scene">読み込んだシーン</param>
	static void Apply(Scene& scene);

	/// <summary>
	/// GameObject の今の Transform（ローカルの位置・回転・スケール）を保存する
	/// </summary>
	/// <param name="gameObject">保存する GameObject</param>
	/// <returns>ファイルに書けたら true</returns>
	static bool Save(const GameObject& gameObject);

	/// <summary>
	/// GameObject の保存を消す（次からはコードで決めた値に戻る）
	/// </summary>
	/// <param name="gameObject">保存を消す GameObject</param>
	/// <returns>ファイルに書けたら true</returns>
	static bool Remove(const GameObject& gameObject);

	/// <summary>
	/// GameObject の Transform が保存されているか
	/// </summary>
	/// <param name="gameObject">調べる GameObject</param>
	/// <returns>保存されているなら true</returns>
	static bool IsSaved(const GameObject& gameObject);

	/// <summary>
	/// 保存先のファイルのパス
	/// </summary>
	/// <param name="scene">シーン</param>
	/// <returns>保存先のファイルのパス</returns>
	static std::string GetFilePath(const Scene& scene);

private:
	// 保存先のフォルダ（シーン名.json を置く）
	static constexpr const char* DIRECTORY = "Resource/Data/Transforms/";
};
