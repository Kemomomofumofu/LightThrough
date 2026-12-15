#pragma once


// ---------- インクルード ---------- // 
#include <DirectXMath.h>
#include <Game/Serialization/ComponentReflection.h>


namespace ecs {
	struct Rigidbody {
		DirectX::XMFLOAT3 linearVelocity{};
		DirectX::XMFLOAT3 angularVelocity{};
		DirectX::XMFLOAT3 force{};
		DirectX::XMFLOAT3 torque{};

		float mass = 1.0;			// 質量
		float drag = 0.0f;			// 抵抗
		float angularDrag = 0.0f;	// 抵抗
		float restitution = 0.0f;	// 反発係数
		float friction = 0.0f;		// 摩擦

		bool applyHorizontalDrag = true; // XZ方向にも抵抗を適用する
		bool useGravity = true;
		bool isStatic = false;
		bool isKinematic = false;
	};
}


ECS_REFLECT_BEGIN(ecs::Rigidbody)
ECS_REFLECT_FIELD_INSPECT_ONLY(linearVelocity),
ECS_REFLECT_FIELD_INSPECT_ONLY(angularVelocity),
ECS_REFLECT_FIELD_INSPECT_ONLY(force),
ECS_REFLECT_FIELD_INSPECT_ONLY(torque),
ECS_REFLECT_FIELD(mass),
ECS_REFLECT_FIELD(drag),
ECS_REFLECT_FIELD(applyHorizontalDrag),
ECS_REFLECT_FIELD(angularDrag),
ECS_REFLECT_FIELD(restitution),
ECS_REFLECT_FIELD(friction),
ECS_REFLECT_FIELD(useGravity),
ECS_REFLECT_FIELD(isStatic),
ECS_REFLECT_FIELD(isKinematic)
ECS_REFLECT_END()


