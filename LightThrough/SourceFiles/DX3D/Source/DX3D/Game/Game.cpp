/**
 * @file Game.cpp
 * @brief ゲーム
 */

 /*---------- インクルード ----------*/
#include <DX3D/Game/Game.h>
#include <DX3D/Graphics/GraphicsEngine.h>
#include <DX3D/Graphics/GraphicsDevice.h>
#include <DX3D/Game/Display.h>
#include <DX3D/Math/Point.h>
#include <Game/Scene/SceneManager.h>
#include <DX3D/Graphics/Textures/TextureRegistry.h>
#include <Game/InputSystem/InputSystem.h>

#include <Game/Systems/Initialization/Resolve/ObjectResolveSystem.h>
#include <Game/Systems/Initialization/Resolve/MoveDirectionSourceResolveSystem.h>
#include <Game/Systems/Initialization/Resolve/LightReferenceResolveSystem.h>
#include <Game/Systems/Initialization/Resolve/MeshHandleResolveSystem.h>
#include <Game/Systems/Initialization/Resolve/TextureHandleResolveSystem.h>

#include <Game/Systems/TransformSystem.h>
#include <Game/Systems/CameraSystem.h>
#include <Game/Systems/Renderers/LightDepthRenderSystem.h>
#include <Game/Systems/Renderers/RenderSystem.h>
#include <Game/Systems/Renderers/SpriteRenderSystem.h>
#include <Game/Systems/Renderers/DebugRenderSystem.h>
#include <Game/Systems/Collisions/ColliderSyncSystem.h>
#include <Game/Systems/Collisions/CollisionResolveSystem.h>
#include <Game/Systems/Physics/GroundDetectionSystem.h>
#include <Game/Systems/Physics/ForceAccumulationSystem.h>
#include <Game/Systems/Physics/IntegrationSystem.h>
#include <Game/Systems/Physics/ClearForcesSystem.h>
#include <Game/Systems/PlayerControllerSystem.h>
#include <Game/Systems/Gimmicks/ShadowTestSystem.h>
#include <Game/Systems/Gimmicks/LightSpawnSystem.h>
#include <Game/Systems/Events/TriggerEventDispatchSystem.h>

#include <Game/Systems/Scenes/TitleSceneInputSystem.h>
#include <Game/Systems/Scenes/TitleSceneVisualSystem.h>

#include <Game/Components/Core/Name.h>
#include <Game/Components/Core/Transform.h>
#include <Game/Components/Core/ObjectRoot.h>
#include <Game/Components/Core/ObjectChild.h>
#include <Game/Components/Render/MeshRenderer.h>
#include <Game/Components/Render/SpriteRenderer.h>
#include <Game/Components/Render/Light.h>
#include <Game/Components/Camera/Camera.h>
#include <Game/Components/Input/CameraController.h>
#include <Game/Components/Input/PlayerController.h>
#include <Game/Components/Input/MoveDirectionSource.h>
#include <Game/Components/Physics/Collider.h>
#include <Game/Components/Physics/Rigidbody.h>
#include <Game/Components/Physics/GroundContact.h>
#include <Game/Components/GamePlay/LightPlaceRequest.h>
#include <Game/Components/Events/TriggerEvents.h>
#include <Game/Components/Scenes/TitleSceneItem.h>
#include <Game/Components/Scenes/TitleSceneState.h>


#include <Debug/DebugUI.h>
#include <Debug/Debug.h>

#pragma region ローカルメソッド
namespace {

	/**
	 * @brief コンポーネントの登録
	 * @param _ecs ECSのコーディネーター
	 */
	void RegisterAllComponents(ecs::Coordinator& _ecs)
	{
		// todo: 自動でComponentを登録する機能が欲しいかも。システム登録段階で、コンポーネントマネージャの中にすでに登録してあったらそのシグネチャを使い、なければ新たにとか...
		_ecs.RegisterComponent<ecs::Transform>();
		_ecs.RegisterComponent<ecs::MeshRenderer>();
		_ecs.RegisterComponent<ecs::SpriteRenderer>();
		_ecs.RegisterComponent<ecs::Camera>();
		_ecs.RegisterComponent<ecs::CameraController>();
		_ecs.RegisterComponent<ecs::Collider>();
		_ecs.RegisterComponent<ecs::Rigidbody>();
		_ecs.RegisterComponent<ecs::GroundContact>();
		_ecs.RegisterComponent<ecs::LightCommon>();
		_ecs.RegisterComponent<ecs::SpotLight>();
		_ecs.RegisterComponent<ecs::PlayerController>();
		_ecs.RegisterComponent<ecs::MoveDirectionSource>();
		_ecs.RegisterComponent<ecs::Name>();
		_ecs.RegisterComponent<ecs::ObjectRoot>();
		_ecs.RegisterComponent<ecs::ObjectChild>();
		_ecs.RegisterComponent<ecs::LightPlaceRequest>();
		_ecs.RegisterComponent<ecs::TriggerTag>();
		_ecs.RegisterComponent<ecs::TriggerContact>();
		_ecs.RegisterComponent<ecs::GrabRequest>();
		_ecs.RegisterComponent<ecs::TitleSceneItem>();
		_ecs.RegisterComponent<ecs::TitleSceneState>();
	}

	/**
	 * @brief システムの登録
	 * @param _ecs ECSのコーディネーター
	 */
	void RegisterAllSystems(ecs::SystemDesc& _systemDesc)
	{
		auto& ecs = _systemDesc.ecs;

		// ---------- 初期化関係 ----------
		_systemDesc.oneShot = true;
		ecs.RegisterSystem<ecs::ObjectResolveSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::MoveDirectionSourceResolveSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::LightReferenceResolveSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::MeshHandleResolveSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::TextureHandleResolveSystem>(_systemDesc);

		// ---------- ゲーム関係 ----------
		_systemDesc.oneShot = false;

		// 入力関係
		ecs.RegisterSystem<ecs::PlayerControllerSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::LightSpawnSystem>(_systemDesc);

		// 力の集計
		ecs.RegisterSystem<ecs::ForceAccumulationSystem>(_systemDesc);

		// 物理予測 速度→位置の仮適用
		ecs.RegisterSystem<ecs::IntegrationSystem>(_systemDesc);

		// Transform → Collider(worldOBB 等) を同期
		ecs.RegisterSystem<ecs::ColliderSyncSystem>(_systemDesc);

		// ShadowMap(ライト深度) の更新
		ecs.RegisterSystem<ecs::LightDepthRenderSystem>(_systemDesc);

		// 影の中にいるか判定
		ecs.RegisterSystem<ecs::ShadowTestSystem>(_systemDesc);
		// 押し出し・反発・摩擦など
		ecs.RegisterSystem<ecs::CollisionResolveSystem>(_systemDesc);
		// トリガーイベント消化
		ecs.RegisterSystem<ecs::TriggerEventDispatchSystem>(_systemDesc);
		// 地面接地判定
		ecs.RegisterSystem<ecs::GroundDetectionSystem>(_systemDesc);

		// 力のクリア等
		ecs.RegisterSystem<ecs::ClearForcesSystem>(_systemDesc);

		// タイトル独自の更新
		ecs.RegisterSystem<ecs::TitleSceneInputSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::TitleSceneVisualSystem>(_systemDesc);

		// 親子解決など
		ecs.RegisterSystem<ecs::TransformSystem>(_systemDesc);

		// カメラ・描画系
		ecs.RegisterSystem<ecs::CameraSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::RenderSystem>(_systemDesc);
		ecs.RegisterSystem<ecs::SpriteRenderSystem>(_systemDesc);

		// デバッグ情報の描画
		ecs.RegisterSystem<ecs::DebugRenderSystem>(_systemDesc);

		// 全システム初期化
		ecs.InitAllSystems();
	}
} // namespace anonymous
#pragma endregion


namespace dx3d {

	/**
	 * @brief コンストラクタ
	 * @param _desc ゲームの定義
	 */
	Game::Game(const GameDesc& _desc)
		: Base({ *std::make_unique<Logger>(_desc.logLevel).release() }),
		logger_ptr_(&logger_)
	{
		// デバッグログ初期化
		debug::Debug::Init(true);
		// COMの初期化(WIC/DirectXTex用
		HRESULT hrCo = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		if (FAILED(hrCo) && hrCo != RPC_E_CHANGED_MODE) {
			DebugLogError("[Game] CoInitializeExに失敗\n");
			__debugbreak();
		}


		// 描画エンジンの生成
		graphics_engine_ = std::make_unique<GraphicsEngine>(GraphicsEngineDesc{ logger_ });
		// ウィンドウの生成
		display_ = std::make_unique<Display>(DisplayDesc{ {logger_, _desc.windowSize}, graphics_engine_->GetGraphicsDevice() });
		try {
			// ImGuiの初期化
			ID3D11Device* device = graphics_engine_->GetGraphicsDevice().GetD3DDevice().Get();
			ID3D11DeviceContext* context = graphics_engine_->GetImmediateContext();
			void* hwnd = display_->GetHandle();
			debug::DebugUI::Init(device, context, hwnd);


			// InputSystem初期化
			input::InputSystem::Get().Init(static_cast<HWND>(display_->GetHandle()));
			// ECSのコーディネーターの生成
			ecs_coordinator_ = std::make_unique<ecs::Coordinator>(dx3d::BaseDesc{ logger_ });
			ecs_coordinator_->Init();

			// SceneManagerの初期化
			scene_manager_ = std::make_unique<scene::SceneManager>(scene::SceneManagerDesc{ {logger_}, *ecs_coordinator_ });

			// Componentの登録
			RegisterAllComponents(*ecs_coordinator_);

			// Systemの登録
			ecs::SystemDesc systemDesc{ {logger_ }, *ecs_coordinator_, *scene_manager_, *graphics_engine_, graphics_engine_->GetMeshRegistry(), graphics_engine_->GetTextureRegistry() };
			RegisterAllSystems(systemDesc);

			// Entity破棄時コールバック設定
			// sceneからEntityを破棄するため
			ecs_coordinator_->SetOnEntityDestroyedCallback(
				[this](ecs::Entity _e) {
					scene_manager_->OnEntityDestroyed(_e);
				}
			);

			ChangeScene("TitleScene");
			input::InputSystem::Get().SetMouseMode(input::MouseMode::Cursor);

			// 時間初期化
			last_time_ = std::chrono::high_resolution_clock::now();

		}
		catch (const std::exception& _e) {
			OutputDebugStringA(("[Init] exception: " + std::string(_e.what()) + "\n").c_str());
			__debugbreak();
		}
		catch (...) {
			OutputDebugStringA("[Init] unknown exception\n");
			__debugbreak();
		}

		DX3DLogInfo("ゲーム開始");
	}

	Game::~Game()
	{
		// ImGuiの破棄
		debug::DebugUI::DisposeUI();
		DX3DLogInfo("ゲーム終了");

		debug::Debug::Log(debug::Debug::LogLevel::LOG_INFO, "ゲーム終了処理中...");
		debug::Debug::Shutdown();
	}


	/**
	 * @brief 更新
	 */
	void Game::OnInternalUpdate()
	{
		auto& inputSystem = input::InputSystem::Get();
		const auto activeScene = scene_manager_->GetActiveScene();
		const bool onTitle = activeScene == "TitleScene";
		const bool onResult = activeScene == "ResultScene";
		const auto hwnd = static_cast<HWND>(display_->GetHandle());
		const bool menuFocused = (onTitle || onResult) && GetForegroundWindow() == hwnd;
		if (menuFocused) {
			inputSystem.SetMouseMode(input::MouseMode::Cursor);
		}
		inputSystem.Update();

		// 時間の更新
		using clock = std::chrono::high_resolution_clock;
		auto now = clock::now();
		std::chrono::duration<float> delta = now - last_time_;
		float dt = delta.count();	// 秒
		last_time_ = now;

		graphics_engine_->SetSwapChain(display_->GetSwapChain());
		if (onTitle || onResult) {
			POINT cursor{};
			RECT client{};
			const bool clicked = inputSystem.IsMouseTrigger(input::MouseButton::Left) &&
				GetCursorPos(&cursor) && ScreenToClient(hwnd, &cursor) &&
				GetClientRect(hwnd, &client) && PtInRect(&client, cursor);
			if (menuFocused && (clicked || inputSystem.IsKeyTrigger(VK_RETURN))) {
				if (onResult) {
					scene_manager_->RequestChangeScene("TitleScene");
				}
				else if (scene_manager_->AddScene("GameRootScene")) {
					scene_manager_->RequestChangeScene("Stage_1");
				}
			}
		}
		else {
			graphics_engine_->BeginFrame();
#if defined(_DEBUG) || defined(DEBUG)
			if (inputSystem.IsKeyTrigger('T')) {
				SaveScene();
			}
#endif
			if (inputSystem.IsKeyTrigger('R')) {
				ReloadScene();
			}

			accumulated_time_ += dt;
			while (accumulated_time_ >= fixed_time_step_) {
				ecs_coordinator_->FixedUpdateAllSystems(fixed_time_step_);
				accumulated_time_ -= fixed_time_step_;
			}
			ecs_coordinator_->UpdateAllSystems(dt);
			ecs_coordinator_->FlushPending();
			graphics_engine_->EndFrame();
		}

		if (scene_manager_->FlushSceneChangeRequest()) {
			const auto nextScene = scene_manager_->GetActiveScene();
			if (nextScene == "ResultScene") {
				scene_manager_->UnloadScene("GameRootScene");
				scene_manager_->ClearPendingTransitionInfo();
				inputSystem.SetMouseMode(input::MouseMode::Cursor);
				accumulated_time_ = 0.0f;
			}
			else if (onTitle && nextScene == "Stage_1") {
				ResetPlayerToStart();
				inputSystem.SetMouseMode(input::MouseMode::Camera);
			}
			else {
				ApplySceneTransitionOffset();
			}
			ecs_coordinator_->ReactivateAllSystems();
			ecs_coordinator_->FlushPending();
		}

		ID3D11RenderTargetView* rtv = display_->GetSwapChain().GetBackBufferRTV();
		auto* context = graphics_engine_->GetImmediateContext();
		context->OMSetRenderTargets(1, &rtv, nullptr);
		const auto screen = scene_manager_->GetActiveScene();
		if (screen == "TitleScene" || screen == "ResultScene" || onTitle) {
			const float background[]{ 0.025f, 0.035f, 0.05f, 1.0f };
			context->ClearRenderTargetView(rtv, background);
			if (screen != "ResultScene") {
				debug::DebugUI::Render("LightThrough", "Click to Start");
			}
			else {
				debug::DebugUI::Render("GAME CLEAR", "Click to Return to Title");
			}
		}
		else {
			debug::DebugUI::Render();
		}
		graphics_engine_->PresentFrame();

#if defined(_DEBUG) || defined(DEBUG)
		if (auto* dev = graphics_engine_->GetGraphicsDevice().GetD3DDevice().Get()) {
			const HRESULT hr = dev->GetDeviceRemovedReason();
			if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || FAILED(hr)) {
				char buf[256]{};
				sprintf_s(buf, "DeviceRemovedReason=0x%08X\n", static_cast<unsigned>(hr));
				OutputDebugStringA(buf);
				__debugbreak();
			}
		}
#endif // _DEBUG || DEBUG

	}

	//! @brief シーンの保存
	void Game::SaveScene()
	{
		if (!scene_manager_) {
			DX3DLogError("SceneManagerが存在しない。");
			return;
		}

		scene_manager_->SaveActiveScene();
	}

	//! @brief シーンのリロード
	void Game::ReloadScene()
	{
		if (!ecs_coordinator_) {
			DX3DLogError("ECS::Coordinatorが存在しない。");
			return;
		}
		if (!scene_manager_) {
			DX3DLogError("SceneManagerが存在しない。");
			return;
		}
		scene_manager_->ReloadAllScene();		// シーンリロード
		ecs_coordinator_->ReactivateAllSystems();	// システムの再アクティブ化
		ecs_coordinator_->FlushPending();			// 保留中の変更を反映

		ResetPlayerToStart();	// プレイヤーをスタート位置にリセット

	}

	//! @brief シーンの切り替え
	void Game::ChangeScene(const scene::SceneData::Id& _newScene)
	{
		scene_manager_->ChangeScene(_newScene);
		ecs_coordinator_->ReactivateAllSystems();	// システムの再アクティブ化
		ecs_coordinator_->FlushPending();			// 保留中の変更を反映
	}

	//! @brief シーン遷移のオフセットを適用
	void Game::ApplySceneTransitionOffset()
	{
		auto& transitionInfo = scene_manager_->GetPendingTransitionInfo();
		if (!transitionInfo) { return; }

		const auto& activeScene = scene_manager_->GetActiveScene();
		if (!activeScene) {
			scene_manager_->ClearPendingTransitionInfo();
			return;
		}

		const auto& entities = scene_manager_->GetEntitiesInScene(*activeScene);

		DirectX::XMFLOAT3 startPos{ 0, 0, 0 };
		bool foundStart = false;
		// スタートポイントとなるEntityを探索
		for (const auto& e : entities) {
			auto* nameComp = ecs_coordinator_->GetComponent<ecs::Name>(e);
			if (nameComp && nameComp->value == transitionInfo->startPointName) {
				auto* tf = ecs_coordinator_->GetComponent<ecs::Transform>(e);
				if (tf) {
					// 子オブジェクトの場合は警告（ローカル座標では正しく計算できない）
					if (ecs_coordinator_->HasComponent<ecs::ObjectChild>(e)) {
						DebugLogWarning("[Game] StartPoint '{}' は子オブジェクトです。ルートに配置してください。",
							transitionInfo->startPointName);
					}
					startPos = tf->position;
					foundStart = true;
				}
				break;
			}
		}
		// 見つからないならオフセットなし
		if (!foundStart) {
			DebugLogWarning("[Game] StartPoint '{}' が見つからない", transitionInfo->startPointName);
			scene_manager_->ClearPendingTransitionInfo();
			return;
		}

		// オフセットを計算
		DirectX::XMFLOAT3 offset = math::Sub(transitionInfo->goalPosition, startPos);

		DebugLogInfo("[Game] goalPos=({}, {}, {}), startPos=({}, {}, {}), offset=({}, {}, {})",
			transitionInfo->goalPosition.x, transitionInfo->goalPosition.y, transitionInfo->goalPosition.z,
			startPos.x, startPos.y, startPos.z,
			offset.x, offset.y, offset.z);

		// オフセットを適用
		for (const auto& e : entities) {
			// 子オブジェクトの場合はオフセットは適用しない（親のTransformに追従するため）
			auto* childComp = ecs_coordinator_->GetComponent<ecs::ObjectChild>(e);
			if (childComp) { continue; }
			auto* tf = ecs_coordinator_->GetComponent<ecs::Transform>(e);
			if (tf) { tf->SetPosition(math::Add(tf->position, offset)); }
		}

		DebugLogInfo("[Game] シーン遷移オフセットを適用: offset=({}, {}, {})", offset.x, offset.y, offset.z);
		scene_manager_->ClearPendingTransitionInfo();
	}

	//! @brief プレイヤーをスタート位置にリセット
	void Game::ResetPlayerToStart()
	{
		if (!ecs_coordinator_ || !scene_manager_) { return; }

		const auto& activeScene = scene_manager_->GetActiveScene();
		if (!activeScene) { return; }

		// 全ロード済みシーンから "StartLight" を探す
		DirectX::XMFLOAT3 startPos{ 0.0f, 2.0f, 0.0f }; // フォールバック
		bool foundStart = false;

		// アクティブシーンのEntityから探索
		const auto& entities = scene_manager_->GetEntitiesInScene(*activeScene);
		for (const auto& e : entities) {
			auto* nameComp = ecs_coordinator_->GetComponent<ecs::Name>(e);
			if (nameComp && nameComp->value == "StartLight") {
				auto* tf = ecs_coordinator_->GetComponent<ecs::Transform>(e);
				if (tf) {
					// StartLightの直下位置（ライトは上から照らすのでy=1程度に補正）
					startPos = { tf->position.x, 1.0f, tf->position.z };
					foundStart = true;
				}
				break;
			}
		}

		if (!foundStart) {
			DebugLogWarning("[Game] StartLight が見つからないため、デフォルト位置を使用");
		}

		// "Player" を探してスタート位置に移動
		// GameRootScene のEntityを探索
		const auto& rootEntities = scene_manager_->GetEntitiesInScene("GameRootScene");
		for (const auto& e : rootEntities) {
			auto* nameComp = ecs_coordinator_->GetComponent<ecs::Name>(e);
			if (nameComp && nameComp->value == "Player") {
				auto* tf = ecs_coordinator_->GetComponent<ecs::Transform>(e);
				if (tf) {
					tf->SetPosition(startPos);
				}
				// Rigidbodyの速度もリセット
				auto* rb = ecs_coordinator_->GetComponent<ecs::Rigidbody>(e);
				if (rb) {
					rb->linearVelocity = { 0.0f, 0.0f, 0.0f };
					rb->angularVelocity = { 0.0f, 0.0f, 0.0f };
					rb->force = { 0.0f, 0.0f, 0.0f };
					rb->torque = { 0.0f, 0.0f, 0.0f };
				}
				DebugLogInfo("[Game] Player をスタート位置にリセット: ({}, {}, {})",
					startPos.x, startPos.y, startPos.z);
				break;
			}
		}
	}
}
