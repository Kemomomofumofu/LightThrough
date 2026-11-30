#pragma once
/**
 * @file ComponentInspector.h
 * @brief リフレクション情報を使ったImGuiコンポーネント描画ユーティリティ
 */

 // ---------- インクルード ---------- //
#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>
#include <type_traits>

#include <imgui.h>

#include <Game/Components/Core/Transform.h>
#include <Game/Components/Physics/Collider.h>

#include <Game/Serialization/ComponentReflection.h>

namespace debug {
	using namespace DirectX;

	/**
	 * @brief 型に応じたImGuiウィジェットを描画
	 * @tparam T 値の型
	 * @param _label 表示ラベル
	 * @param _value 編集対象の値
	 * @param _speed ドラッグ速度
	 * @return 値が変更された場合 true
	 */
	template<typename T>
	bool DrawValueWidget(const char* _label, T& _value, float _speed = 0.05f)
	{
		// bool
		if constexpr (std::is_same_v<T, bool>) {
			return ImGui::Checkbox(_label, &_value);
		}
		// float
		else if constexpr (std::is_same_v<T, float>) {
			return ImGui::DragFloat(_label, &_value, _speed);
		}
		// int
		else if constexpr (std::is_same_v<T, int>) {
			return ImGui::DragInt(_label, &_value, static_cast<int>(_speed * 10.0f));
		}
		// uint32_t
		else if constexpr (std::is_same_v<T, uint32_t>) {
			int tmp = static_cast<int>(_value);
			bool ch = ImGui::DragInt(
				_label,
				&tmp,
				static_cast<int>(_speed * 10.0f),
				0
			);

			if (ch) {
				_value = static_cast<uint32_t>((std::max)(tmp, 0));
			}

			return ch;
		}
		// string
		else if constexpr (std::is_same_v<T, std::string>) {
			char buf[256];
			std::snprintf(buf, sizeof(buf), "%s", _value.c_str());

			if (ImGui::InputText(_label, buf, sizeof(buf))) {
				_value = buf;
				return true;
			}

			return false;
		}
		// enum（整数として編集）
		else if constexpr (std::is_enum_v<T>) {
			using UT = std::underlying_type_t<T>;

			int tmp = static_cast<int>(static_cast<UT>(_value));
			bool ch = ImGui::DragInt(
				_label,
				&tmp,
				1,
				(std::numeric_limits<int>::min)(),
				(std::numeric_limits<int>::max)()
			);

			if (ch) {
				_value = static_cast<T>(static_cast<UT>(tmp));
			}

			return ch;
		}
		// Vec4Like
		else if constexpr (ecs_serial::Vec4Like<T>) {
			float arr[4]{ _value.x, _value.y, _value.z, _value.w };

			if (ImGui::DragFloat4(_label, arr, _speed)) {
				_value.x = arr[0];
				_value.y = arr[1];
				_value.z = arr[2];
				_value.w = arr[3];

				return true;
			}

			return false;
		}
		// Vec3Like
		else if constexpr (ecs_serial::Vec3Like<T>) {
			float arr[3]{ _value.x, _value.y, _value.z };

			if (ImGui::DragFloat3(_label, arr, _speed)) {
				_value.x = arr[0];
				_value.y = arr[1];
				_value.z = arr[2];

				return true;
			}

			return false;
		}
		// Vec2Like
		else if constexpr (ecs_serial::Vec2Like<T>) {
			float arr[2]{ _value.x, _value.y };

			if (ImGui::DragFloat2(_label, arr, _speed)) {
				_value.x = arr[0];
				_value.y = arr[1];

				return true;
			}

			return false;
		}
		// 未対応
		else {
			ImGui::TextDisabled("%s (unsupported type)", _label);
			return false;
		}
	}

	/**
	 * @brief リフレクション情報からコンポーネントの全フィールドを描画
	 * @tparam Comp コンポーネント型
	 * @param _comp 編集対象のコンポーネント
	 * @param _speed ドラッグ速度
	 * @return 値が変更された場合 true
	 */
	template<typename Comp>
	bool DrawReflectedComponentFields(Comp& _comp, float _speed)
	{
		bool changed = false;

		auto fields = ecs_serial::TypeReflection<Comp>::Fields();

		ecs_serial::for_each(fields, [&](auto&& _fieldInfo) {
			if (ecs_serial::HasFlag(
				_fieldInfo.flags,
				ecs_serial::FieldFlag::Inspect
			)) {
				auto& member = _comp.*(_fieldInfo.member);
				const char* fname = _fieldInfo.name.data();

				changed |= DrawValueWidget(fname, member, _speed);
			}
			});

		return changed;
	}

	template<>
	inline bool DrawReflectedComponentFields<ecs::Transform>(
		ecs::Transform& _tf,
		float _speed
	)
	{
		bool changed = false;

		// position
		{
			XMFLOAT3 tmp = _tf.position;

			if (DrawValueWidget("Position", tmp, _speed)) {
				_tf.SetPosition(tmp);
				changed = true;
			}
		}

		// scale
		{
			XMFLOAT3 tmp = _tf.scale;

			if (DrawValueWidget("Scale", tmp, _speed)) {
				_tf.SetScale(tmp);
				changed = true;
			}
		}

		// rotation（quat + euler）
		{
			XMFLOAT4 qtmp = _tf.rotationQuat;

			if (DrawValueWidget("Rotation (Quat)", qtmp, _speed * 0.5f)) {
				XMVECTOR q = XMVectorSet(
					qtmp.x,
					qtmp.y,
					qtmp.z,
					qtmp.w
				);

				q = XMQuaternionNormalize(q);

				XMFLOAT4 norm;
				XMStoreFloat4(&norm, q);

				_tf.SetRotation(norm);
				changed = true;
			}

			_tf.SyncEulerFromQuat();

			auto euler = _tf.GetRotationEulerDeg();
			float deg[3]{ euler.x, euler.y, euler.z };

			if (ImGui::DragFloat3("Rotation (deg)", deg, 0.5f)) {
				_tf.SetRotationEulerDeg({ deg[0], deg[1], deg[2] });
				changed = true;
			}
		}

		ImGui::Separator();

		// 方向ベクトル確認表示
		{
			auto& f = _tf.GetForward();
			auto& r = _tf.GetRight();
			auto& u = _tf.GetUp();

			ImGui::Text("Fwd:(%.2f %.2f %.2f)", f.x, f.y, f.z);
			ImGui::Text("Right:(%.2f %.2f %.2f)", r.x, r.y, r.z);
			ImGui::Text("Up:(%.2f %.2f %.2f)", u.x, u.y, u.z);
		}

		return changed;
	}

	template<>
	inline bool DrawReflectedComponentFields<ecs::Collider>(
		ecs::Collider& _collider,
		float _speed
	)
	{
		bool changed = false;

		const char* shapeItems[] = { "Sphere", "Box" };
		int current = static_cast<int>(_collider.type);

		if (ImGui::Combo(
			"ShapeType",
			&current,
			shapeItems,
			IM_ARRAYSIZE(shapeItems)
		)) {
			_collider.type = static_cast<collision::ShapeType>(current);
			_collider.shapeDirty = true;
			changed = true;
		}

		switch (_collider.type)
		{
		case collision::ShapeType::Sphere:
		{
			if (ImGui::DragFloat(
				"Radius",
				&_collider.sphere.radius,
				_speed,
				0.01f
			)) {
				_collider.shapeDirty = true;
				changed = true;
			}

			break;
		}
		case collision::ShapeType::Box:
		{
			if (ImGui::DragFloat3(
				"HalfExtents",
				&_collider.box.halfExtents.x,
				_speed
			)) {
				_collider.shapeDirty = true;
				changed = true;
			}

			break;
		}
		default:
			break;
		}

		XMFLOAT3 offset = _collider.offset;

		if (DrawValueWidget("Offset", offset, _speed)) {
			_collider.offset = offset;
			_collider.shapeDirty = true;
			changed = true;
		}

		if (ImGui::Checkbox("IsTrigger", &_collider.isTrigger)) {
			changed = true;
		}

		if (ImGui::Checkbox("IsStatic", &_collider.isStatic)) {
			changed = true;
		}

		return changed;
	}

} // namespace debug