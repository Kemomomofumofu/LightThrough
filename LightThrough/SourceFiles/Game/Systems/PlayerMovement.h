#pragma once
/**
 * @file PlayerMovement.h
 * @brief 物理更新1回分のプレイヤー速度を計算する。
 */

#include <algorithm>
#include <cmath>
#include <utility>
#include <DirectXMath.h>
#include <Game/Components/Input/PlayerController.h>

namespace ecs::player_movement {
	//! @brief 視点の水平角から目標速度を求め、XZ速度を加速度の範囲内で近づける。
	inline void UpdateHorizontalVelocity(const PlayerController& _pc, DirectX::XMFLOAT3& _velocity,
		float _yaw, bool _grounded, float _dt)
	{
		const auto& input = _pc.moveInput;
		const float length = std::sqrt(input.right * input.right + input.forward * input.forward);
		const bool moving = length > 0.0f;
		if (!moving && !_grounded) { return; } // 空中の無入力時は踏み切った速度を保つ。

		const float speed = moving ? (std::max)(0.0f, _pc.moveSpeed) / length : 0.0f;
		const float sinYaw = std::sin(_yaw);
		const float cosYaw = std::cos(_yaw);
		const float targetX = (input.right * cosYaw + input.forward * sinYaw) * speed;
		const float targetZ = (input.forward * cosYaw - input.right * sinYaw) * speed;

		const float dx = targetX - _velocity.x;
		const float dz = targetZ - _velocity.z;
		const float distance = std::sqrt(dx * dx + dz * dz);
		const float acceleration = _grounded
			? (moving ? _pc.groundAcceleration : _pc.groundDeceleration)
			: _pc.airAcceleration;
		const float maxChange = (std::max)(0.0f, acceleration) * _dt;
		if (distance <= maxChange) {
			_velocity.x = targetX;
			_velocity.z = targetZ;
			return;
		}

		const float ratio = maxChange / distance;
		_velocity.x += dx * ratio;
		_velocity.z += dz * ratio;
	}

	//! @brief 接地猶予と先行入力を物理時間で管理し、ジャンプ成立時だけ上向きの初速を与える。
	inline void UpdateJump(PlayerController& _pc, DirectX::XMFLOAT3& _velocity, bool _grounded, float _dt)
	{
		const bool pressed = std::exchange(_pc.moveInput.jumpPressed, false);
		const bool onFloor = _grounded && _velocity.y <= 0.0f;
		_pc.coyoteRemaining = onFloor ? _pc.coyoteTime : (std::max)(0.0f, _pc.coyoteRemaining - _dt);
		_pc.jumpBufferRemaining = pressed ? _pc.jumpBufferTime : (std::max)(0.0f, _pc.jumpBufferRemaining - _dt);

		// 猶予を0秒に設定しても、接地中の押下はその場で受け付ける。
		if ((onFloor || _pc.coyoteRemaining > 0.0f) && (pressed || _pc.jumpBufferRemaining > 0.0f)) {
			_velocity.y = _pc.jumpForce;
			_pc.coyoteRemaining = 0.0f;
			_pc.jumpBufferRemaining = 0.0f;
		}
	}
}
