#pragma once

#include <vector>
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

// 決めた点（ウェイポイント）を順に走って回る（タイトルで主人公を走らせる）
// 最後の点に着いたら、最初の点へ瞬間移動してまた走る（旧版と同じ動き。画面の外で戻るので見えない）。
// Unity なら NavMeshAgent に巡回先を順に渡すところ。ここは障害物が無いので、まっすぐ向かうだけにしている。
class WaypointPatrol : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="waypoints">回る点（ワールド。2 つ以上）</param>
	/// <param name="speed">走る速さ（m/秒）</param>
	WaypointPatrol(const std::vector<Vector3>& waypoints, float speed);

	const char* GetTypeName() const override;
	void Start() override;
	void Update() override;
	void OnDrawGizmos() override;
	void OnInspectorGUI() override;

private:
	// 着いたとみなす距離（m）
	static constexpr float ARRIVE_DISTANCE = 0.5f;

	// 向きを変える速さ（度/秒）
	static constexpr float TURN_SPEED = 540.0f;

	/// <summary>
	/// 最初の点から走り直す
	/// </summary>
	void Restart();

	std::vector<Vector3> waypoints_;
	float speed_ = 3.0f;
	int targetIndex_ = 1;
};
