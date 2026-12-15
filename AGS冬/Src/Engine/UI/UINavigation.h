#pragma once

// メニュー操作の入力（Unity の EventSystem + InputModule の「UI 用の入力」相当）
// ゲームの操作（キーコンフィグで変えられるもの）とは分け、メニューはいつも同じ操作で動かせるようにする。
//   上下左右：矢印 / WASD / 十字キー / 左スティック（押し続けると一定間隔でくり返す）
//   決定    ：Enter / Space / A　　戻る：Esc / BackSpace / B　　メニュー：Esc / Start　　タブ切り替え：Q・E / LB・RB
// 1 回の入力を 2 つのメニューが同時に受け取らないよう、受け取ったメニューは Consume を呼ぶ。
class UINavigation
{
public:
	// 押し続けたとき、くり返しが始まるまでの時間（秒）
	static constexpr float REPEAT_DELAY = 0.4f;

	// くり返しの間隔（秒）
	static constexpr float REPEAT_INTERVAL = 0.08f;

	// スティックを倒したと見なす量
	static constexpr float STICK_THRESHOLD = 0.5f;

	/// <summary>
	/// 入力を更新する（Application が Input::Update の後に毎フレーム呼ぶ）
	/// </summary>
	/// <param name="unscaledDeltaTime">経過時間（timeScale の影響を受けない）</param>
	static void Update(float unscaledDeltaTime);

	/// <summary>
	/// 上が押されたか（押した瞬間と、押し続けたときのくり返し）
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsUp();

	/// <summary>
	/// 下が押されたか（押した瞬間と、押し続けたときのくり返し）
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsDown();

	/// <summary>
	/// 左が押されたか（押した瞬間と、押し続けたときのくり返し）
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsLeft();

	/// <summary>
	/// 右が押されたか（押した瞬間と、押し続けたときのくり返し）
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsRight();

	/// <summary>
	/// 決定が押されたか
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsSubmit();

	/// <summary>
	/// 戻るが押されたか
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsCancel();

	/// <summary>
	/// メニューを開くボタン（Esc / Start）が押されたか（ポーズを開くとき用）
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsMenu();

	/// <summary>
	/// 前のタブへが押されたか
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsPreviousTab();

	/// <summary>
	/// 次のタブへが押されたか
	/// </summary>
	/// <returns>押されたら true</returns>
	static bool IsNextTab();

	/// <summary>
	/// このフレームの入力を使い切る（以降、このフレームは何も押されていない扱いにする）
	/// </summary>
	static void Consume();

private:
	// 方向
	enum DIRECTION
	{
		DIRECTION_UP,
		DIRECTION_DOWN,
		DIRECTION_LEFT,
		DIRECTION_RIGHT,
		DIRECTION_COUNT,
	};

	/// <summary>
	/// 方向が押されているか（キー・十字キー・スティックのどれか）
	/// </summary>
	/// <param name="direction">方向</param>
	/// <returns>押されていれば true</returns>
	static bool IsDirectionHeld(int direction);

	static bool isTriggered_[DIRECTION_COUNT];
	static float heldTime_[DIRECTION_COUNT];
	static float repeatTimer_[DIRECTION_COUNT];
	static bool isSubmit_;
	static bool isCancel_;
	static bool isMenu_;
	static bool isPreviousTab_;
	static bool isNextTab_;
};
