#pragma once
/**
 * @file PlayerController.h
 * @brief プレイヤー操作に必要なデータ
 */

// ---------- インクルード ---------- // 
#include <deque>
#include <Game/Serialization/ComponentReflection.h>


namespace ecs {
	//! @brief 描画フレームの入力を物理更新へ渡す。
	struct PlayerMoveInput {
		float right = 0.0f;
		float forward = 0.0f;
		bool jumpPressed = false;

		//! @brief 移動は最新の方向で上書きし、ジャンプの押下だけは物理更新まで保持する。
		void Sample(float _right, float _forward, bool _jumpPressed)
		{
			right = _right;
			forward = _forward;
			jumpPressed = jumpPressed || _jumpPressed;
		}
	};

	struct PlayerController {
		float moveSpeed = 7.2f;           // 水平の目標速度（距離/秒）
		float groundAcceleration = 60.0f; // 地上の加速度（距離/秒の2乗）
		float groundDeceleration = 90.0f; // キーを離したときの減速度
		float airAcceleration = 18.0f;    // 空中の方向修正に使う加速度
		float jumpForce = 6.5f;           // ジャンプ初速
		float coyoteTime = 0.10f;         // 足場を離れた後のジャンプ猶予（秒）
		float jumpBufferTime = 0.12f;     // 着地前のジャンプ先行入力（秒）

		// 実行中だけ使用する入力と残り時間。シーンには保存しない。
		PlayerMoveInput moveInput{};
		float coyoteRemaining = 0.0f;
		float jumpBufferRemaining = 0.0f;

		// キャッシュ
		Entity handLight{}; // 手に持っているライトのエンティティ
		std::string handLightName = "PlayerLight"; // 手持ちライト名前
		std::deque<Entity> ownedLights{}; // 所持しているライトのエンティティ
		size_t maxOwnedLights = 1; // 所持可能なライトの最大数
	};
}

ECS_REFLECT_BEGIN(ecs::PlayerController)
ECS_REFLECT_FIELD(moveSpeed),
ECS_REFLECT_FIELD(groundAcceleration),
ECS_REFLECT_FIELD(groundDeceleration),
ECS_REFLECT_FIELD(airAcceleration),
ECS_REFLECT_FIELD(jumpForce),
ECS_REFLECT_FIELD(coyoteTime),
ECS_REFLECT_FIELD(jumpBufferTime),
ECS_REFLECT_FIELD(handLightName),
ECS_REFLECT_FIELD(maxOwnedLights)
ECS_REFLECT_END()