/**
 * @file DebugUI.cpp
 * @brief ImGuiを使ったデバッグクラス
 * @author Arima Keita
 * @date 2025-09-15
 */

 // ---------- インクルード ---------- //
#include <Debug/DebugUI.h>

namespace debug {
	std::vector<std::function<void(void)>> debug::DebugUI::debug_functions_{};

	/**
	 * @brief ImGuiの初期化
	 * @param _device D3D11デバイス
	 * @param _context D3D11デバイスコンテキスト
	 */
	void DebugUI::Init(ID3D11Device* _device, ID3D11DeviceContext* _context, void* _hwnd)
	{
		// ImGuiの初期化
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // キーボードによるナビゲーションを有効化
		// ImGuiのスタイル
		ImGui::StyleColorsDark();		// ダーク
		//ImGui::StyleColorsLight();	// ライト

		// ImGuiのバックエンド初期化
		ImGui_ImplWin32_Init(_hwnd);
		ImGui_ImplDX11_Init(_device, _context);
	}
	/**
	 * @brief デバッグ関数の登録
	 * @param _func 登録する関数
	 */
	void DebugUI::ResistDebugFunction(std::function<void(void)> _func)
	{
#if defined(DEBUG) || defined(_DEBUG)
		debug_functions_.emplace_back(std::move(_func));
#endif // DEBUG || _DEBUG

	}
	/**
	 * @brief デバッグUIの描画
	 */
	void DebugUI::Render(const char* _heading, const char* _prompt)
	{
#if !defined(DEBUG) && !defined(_DEBUG)
		if (!_heading) { return; }
#endif
		ImGui_ImplDX11_CreateDeviceObjects();	// なぜかこれを明示的に呼び出さないとフォントが崩れる

		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		if (_heading) {
			const auto* viewport = ImGui::GetMainViewport();
			const auto center = viewport->GetCenter();
			auto* draw = ImGui::GetForegroundDrawList();
			auto* font = ImGui::GetFont();
			const auto drawCentered = [&](const char* text, float size, float y, ImU32 color) {
				const auto bounds = font->CalcTextSizeA(size, viewport->Size.x, 0.0f, text);
				draw->AddText(font, size, ImVec2(center.x - bounds.x * 0.5f, y), color, text);
			};
			drawCentered(_heading, 42.0f, center.y - 44.0f, IM_COL32(245, 248, 255, 255));
			drawCentered(_prompt, 20.0f, center.y + 16.0f, IM_COL32(190, 205, 224, 255));
		}
#if defined(DEBUG) || defined(_DEBUG)
		else {
			ImGui::Begin("Debug Information");
			const auto& io = ImGui::GetIO();
			ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
			ImGui::End();

			for (auto& func : debug_functions_) {
				func();
			}
			ImGui::ShowMetricsWindow();
		}
#endif
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	}
	/**
	 * @brief デバッグUIの破棄
	 */
	void DebugUI::DisposeUI()
	{
		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}
}
