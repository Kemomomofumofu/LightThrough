/**
 * @file PlayerControllerSystem.cpp
 * @brief プレイヤーを操作するシステム
 */

 // ---------- インクルード ---------- // 
#include <Game/Systems/PlayerControllerSystem.h>
#include <Game/ECS/Coordinator.h>
#include <Game/InputSystem/InputSystem.h>

#include <Game/Components/Input/PlayerController.h>
#include <Game/Components/Core/Transform.h>
#include <Game/Components/Physics/Rigidbody.h>
#include <Game/Components/Physics/GroundContact.h>
#include <Game/Components/Input/MoveDirectionSource.h>
#include <Game/Components/Input/CameraController.h>
#include <Game/Components/GamePlay/LightPlaceRequest.h>
#include <Game/Components/Render/Light.h>

#include <Game/Systems/PlayerMovement.h>
#include <Debug/Debug.h>
namespace ecs {
	//! @brief 移動・接地判定に必要なコンポーネントを持つプレイヤーを登録する。
	void PlayerControllerSystem::Init()
	{
		Signature signature;
		signature.set(ecs_.GetComponentType<Transform>());
		signature.set(ecs_.GetComponentType<PlayerController>());
		signature.set(ecs_.GetComponentType<Rigidbody>());
		signature.set(ecs_.GetComponentType<MoveDirectionSource>());
		signature.set(ecs_.GetComponentType<GroundContact>());
		ecs_.SetSystemSignature<PlayerControllerSystem>(signature);
	}

	//! @brief 物理更新の前に、移動方向とジャンプ・ライトの押下を1フレームにつき一度取得する。
	void PlayerControllerSystem::CaptureInput()
	{
		const auto& input = input::InputSystem::Get();
		const float right = float(input.IsKeyDown('D')) - float(input.IsKeyDown('A'));
		const float forward = float(input.IsKeyDown('W')) - float(input.IsKeyDown('S'));
		const bool jump = input.IsKeyTrigger(VK_SPACE);
		for (auto e : entities_) {
			auto pc = ecs_.GetComponent<PlayerController>(e);
			if (!input.IsInputEnabled()) {
				pc->moveInput = {};
				pc->jumpBufferRemaining = 0.0f;
				continue;
			}
			pc->moveInput.Sample(right, forward, jump);
		}

		// ライト生成リクエスト取得
		if (input.IsMouseTrigger(input::MouseButton::Left)) { request_spawn_light_ = true; }
		if (input.IsMouseTrigger(input::MouseButton::Right)) { request_despawn_light_ = true; }

		//// 手持ちライト切り替え
		//if (input.IsMouseTrigger(input::MouseButton::Middle)) { toggle_hand_light_ = true; }
	}

	//! @brief カメラの向きと接地状態に応じて速度を更新し、ライトの操作を反映する。
	void PlayerControllerSystem::FixedUpdate(float _fixedDt)
	{
		for (auto e : entities_) {
			auto tf = ecs_.GetComponent<Transform>(e);
			auto pc = ecs_.GetComponent<PlayerController>(e);
			auto rb = ecs_.GetComponent<Rigidbody>(e);
			auto mds = ecs_.GetComponent<MoveDirectionSource>(e);
			auto gc = ecs_.GetComponent<GroundContact>(e);

			float yaw = 0.0f;
			if (mds->target.IsInitialized() && ecs_.HasComponent<CameraController>(mds->target)) {
				yaw = ecs_.GetComponent<CameraController>(mds->target)->yaw;
			}
			else {
				yaw = tf->GetYaw();
			}

			player_movement::UpdateHorizontalVelocity(*pc, rb->linearVelocity, yaw, gc->isGrounded, _fixedDt);
			player_movement::UpdateJump(*pc, rb->linearVelocity, gc->isGrounded, _fixedDt);

			// ---------- ライト生成 ---------- // 
			if (request_spawn_light_) {
				Entity camEntity{};
				if (mds->target.IsInitialized()) {
					camEntity = mds->target;
				}
				else {
					camEntity = e;
				}

				LightPlaceRequest req{};
				auto camTf = ecs_.GetComponent<Transform>(camEntity);
				req.spawnPos = camTf->GetWorldPosition();
				req.spawnDir = camTf->GetWorldForwardCached();

				ecs_.RequestAddComponent<LightPlaceRequest>(e, req);
			}
			// ---------- ライト破棄 ---------- //
			if (request_despawn_light_) {
				if (pc->ownedLights.size() != 0) {
					Entity lightEntity = pc->ownedLights.front();
					pc->ownedLights.pop_front();
					ecs_.RequestDestroyEntity(lightEntity);
				}
			}


			// ---------- 手持ちライトON/OFF ---------- //
			if(toggle_hand_light_) {
				if (pc->handLight.IsInitialized() && ecs_.IsValidEntity(pc->handLight)) {
					auto lightCommon = ecs_.GetComponent<LightCommon>(pc->handLight);
					lightCommon->enabled = !lightCommon->enabled;
				}
				else {
					DebugLogError("[PlayerControllerSystem] 手持ちライトが存在しない。\n");
				}
			}
		}

		// 押下イベントだけ消費し、移動方向は次の入力取得まで維持する。
		request_spawn_light_ = false;
		request_despawn_light_ = false;
		toggle_hand_light_ = false;

	}
} // namespace ecs