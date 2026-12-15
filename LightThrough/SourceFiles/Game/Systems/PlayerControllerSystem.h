#pragma once


// ---------- インクルード ---------- // 
#include <Game/ECS/ISystem.h>

namespace ecs {
	class PlayerControllerSystem : public ISystem
	{
	public:
		//! @brief 操作対象の管理に使うECSを受け取る。
		explicit PlayerControllerSystem(const ecs::SystemDesc& _desc)
			: ISystem(_desc) {}

		void Init() override;
		void CaptureInput();
		void FixedUpdate(float _fixedDt) override;

	private:
		// ライトリクエスト
		bool request_spawn_light_ = false;
		bool request_despawn_light_ = false;

		// 手持ちライトON/OFF
		bool toggle_hand_light_ = false;
	};
} // namespace ecs