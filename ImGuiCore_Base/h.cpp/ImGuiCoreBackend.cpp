#include"ImGuiCoreBackend.h"

#include"imgui.h"
#include"backends/imgui_impl_win32.h"
#include"backends/imgui_impl_dx11.h"

#include<Windows.h>
#include<d3d11.h>
#include<dxgi.h>

// 显式链接：imgui_impl_dx11.cpp 只 #pragma comment(lib,"d3dcompiler")，
// d3d11/dxgi 需本 TU 声明，否则 LNK2019。
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "user32.lib")

// imgui 官方 Win32 后端的窗口过程处理函数（imgui_impl_win32.h 里声明为
// extern IMGUI_IMPL_API；此处显式前置，避免在匿名 namespace 内声明成内部符号）。
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
	HWND, UINT, WPARAM, LPARAM);
#include<cstdio>
#include<cstring>

// 官方后端在关闭 D3D11 调试层时不需要额外声明；
// imgui_impl_dx11.cpp 自带 #pragma comment(lib,"d3dcompiler")，
// Win32 后端自带 gdi32/dwmapi。

namespace Q_A {
	namespace ImGuiCoreBackend {

		namespace {
			// 窗口过程转发：imgui 官方要求把消息交给 ImGui_ImplWin32_WndProcHandler。
			// 声明在 imgui_impl_win32.h 里为 extern IMGUI_IMPL_API。
			LRESULT WINAPI WndProcForward(HWND H, UINT Msg, WPARAM W, LPARAM L)
			{
				if (ImGui_ImplWin32_WndProcHandler(H, Msg, W, L)) return 1;

				switch (Msg) {
				case WM_SIZE:
					return 0;
				case WM_SYSCOMMAND:
					// 屏蔽 Alt+Enter 全屏切换（诊断窗口不需要）
					if ((W & 0xfff0) == SC_KEYMENU) return 0;
					break;
				case WM_DESTROY:
					PostQuitMessage(0);
					return 0;
				case WM_CLOSE:
					PostQuitMessage(0);
					return 0;
				}
				return DefWindowProc(H, Msg, W, L);
			}

			// 创建 D3D11 设备 + 交换链。DriverType 由调用方选定（HARDWARE / WARP）。
			bool CreateDeviceD3D(HWND Hwnd, unsigned int Width, unsigned int Height,
				D3D_DRIVER_TYPE DriverType, BackendState& St)
			{
				DXGI_SWAP_CHAIN_DESC Sd;
				ZeroMemory(&Sd, sizeof(Sd));
				Sd.BufferCount = 2;
				Sd.BufferDesc.Width = 0;
				Sd.BufferDesc.Height = 0;
				Sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
				Sd.BufferDesc.RefreshRate.Numerator = 60;
				Sd.BufferDesc.RefreshRate.Denominator = 1;
				Sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
				Sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
				Sd.OutputWindow = Hwnd;
				Sd.SampleDesc.Count = 1;
				Sd.SampleDesc.Quality = 0;
				Sd.Windowed = TRUE;
				Sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

				UINT CreateFlags = 0;
				D3D_FEATURE_LEVEL FeatureLevel;
				const D3D_FEATURE_LEVEL FeatureLevelArray[2] = {
					D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };

				ID3D11Device* Device = nullptr;
				ID3D11DeviceContext* Ctx = nullptr;
				IDXGISwapChain* Swap = nullptr;
				HRESULT Hr = D3D11CreateDeviceAndSwapChain(
					nullptr, DriverType, nullptr, CreateFlags,
					FeatureLevelArray, 2, D3D11_SDK_VERSION,
					&Sd, &Swap, &Device, &FeatureLevel, &Ctx);
				if (FAILED(Hr)) return false;

				ID3D11RenderTargetView* Rtv = nullptr;
				ID3D11Texture2D* BackBuffer = nullptr;
				if (FAILED(Swap->GetBuffer(0, IID_PPV_ARGS(&BackBuffer))) || BackBuffer == nullptr) {
					Swap->Release(); Device->Release(); Ctx->Release();
					return false;
				}
				Hr = Device->CreateRenderTargetView(BackBuffer, nullptr, &Rtv);
				BackBuffer->Release();
				if (FAILED(Hr)) {
					Swap->Release(); Device->Release(); Ctx->Release();
					return false;
				}

				St.Device = Device;
				St.DeviceContext = Ctx;
				St.SwapChain = Swap;
				St.RenderTarget = Rtv;
				return true;
			}
		}

		bool CreateWindowBackend(unsigned int Width, unsigned int Height,
			const char* Title, BackendState& Out)
		{
			Out = BackendState();

			HINSTANCE Inst = GetModuleHandleA(nullptr);
			const wchar_t* ClassName = L"Q_A_ImGuiCore_Window";

			WNDCLASSEXW Wc;
			ZeroMemory(&Wc, sizeof(Wc));
			Wc.cbSize = sizeof(Wc);
			Wc.style = CS_OWNDC;
			Wc.lpfnWndProc = WndProcForward;
			Wc.hInstance = Inst;
			Wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
			Wc.lpszClassName = ClassName;
			// 已注册则忽略失败（同一进程多次 Init 场景）
			RegisterClassExW(&Wc);

			// 标题必须是宽字符：传入的 Title 是按 GBK 收下的窄字节流
			// （本库一直的约定，见 ImGuiInit 的注释），直接塞进
			// CreateWindowExW 的宽参数位置会得到乱码或空标题。
			// 先按系统 ANSI（936=GBK）转宽字符，失败才退回 ASCII 兜底。
			wchar_t WideTitle[512];
			WideTitle[0] = 0;
			if (Title != nullptr && Title[0] != '\0') {
				if (MultiByteToWideChar(936, 0, Title, -1, WideTitle, 512) <= 0) {
					// 不是合法 GBK（可能已经是 UTF-8）：按 UTF-8 再试一次
					if (MultiByteToWideChar(CP_UTF8, 0, Title, -1, WideTitle, 512) <= 0) {
						for (int I = 0; I < 511 && Title[I] != '\0'; I++) {
							WideTitle[I] = (wchar_t)(unsigned char)Title[I];
						}
						WideTitle[511] = 0;
					}
				}
			}
			if (WideTitle[0] == 0) wcscpy_s(WideTitle, L"Q_A ImGui");

			HWND Hwnd = CreateWindowExW(0, ClassName, WideTitle,
				WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
				(int)Width, (int)Height, nullptr, nullptr, Inst, nullptr);
			if (Hwnd == nullptr) {
				fprintf(stderr, "[IMGUI] CreateWindowExW failed (%lu)\n", GetLastError());
				return false;
			}
			Out.Hwnd = Hwnd;
			Out.Width = Width;
			Out.Height = Height;

			// 先试硬件，失败回退 WARP（方案 C.8 降级链）
			if (CreateDeviceD3D(Hwnd, Width, Height, D3D_DRIVER_TYPE_HARDWARE, Out)) {
				Out.Kind = BackendHardware;
			}
			else if (CreateDeviceD3D(Hwnd, Width, Height, D3D_DRIVER_TYPE_WARP, Out)) {
				Out.Kind = BackendWarp;
				fprintf(stderr, "[IMGUI] D3D11 hardware unavailable; fell back to WARP\n");
			}
			else {
				fprintf(stderr, "[IMGUI] D3D11 device creation failed (hardware + WARP)\n");
				DestroyWindow(Hwnd);
				Out.Hwnd = nullptr;
				Out.Kind = BackendNone;
				return false;
			}

			IMGUI_CHECKVERSION();
			if (!ImGui_ImplWin32_Init(Hwnd)) {
				fprintf(stderr, "[IMGUI] ImGui_ImplWin32_Init failed\n");
				DestroyWindowBackend(Out);
				return false;
			}
			Out.Win32InitDone = true;

			if (!ImGui_ImplDX11_Init((ID3D11Device*)Out.Device,
				(ID3D11DeviceContext*)Out.DeviceContext)) {
				fprintf(stderr, "[IMGUI] ImGui_ImplDX11_Init failed\n");
				DestroyWindowBackend(Out);
				return false;
			}
			Out.Dx11InitDone = true;

			ShowWindow(Hwnd, SW_SHOWDEFAULT);
			UpdateWindow(Hwnd);
			return true;
		}

		bool PumpMessages(BackendState& St)
		{
			MSG Msg;
			while (PeekMessage(&Msg, nullptr, 0U, 0U, PM_REMOVE)) {
				TranslateMessage(&Msg);
				DispatchMessage(&Msg);
				if (Msg.message == WM_QUIT) {
					St.QuitRequested = true;
					return false;
				}
			}
			return !St.QuitRequested;
		}

		void NewFrame(BackendState& St)
		{
			if (St.Kind == BackendNone) return;
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
		}

		void RenderDrawData(BackendState& St)
		{
			if (St.Kind == BackendNone) return;
			if (St.RenderTarget == nullptr || St.DeviceContext == nullptr ||
				St.SwapChain == nullptr) return;

			ID3D11DeviceContext* Ctx = (ID3D11DeviceContext*)St.DeviceContext;
			ID3D11RenderTargetView* Rtv = (ID3D11RenderTargetView*)St.RenderTarget;
			const float Clear[4] = { 0.06f, 0.08f, 0.10f, 1.0f };
			Ctx->OMSetRenderTargets(1, &Rtv, nullptr);
			Ctx->ClearRenderTargetView(Rtv, Clear);
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			((IDXGISwapChain*)St.SwapChain)->Present(1, 0);
		}

		void DestroyWindowBackend(BackendState& St)
		{
			if (St.Dx11InitDone) {
				ImGui_ImplDX11_Shutdown();
				St.Dx11InitDone = false;
			}
			if (St.Win32InitDone) {
				ImGui_ImplWin32_Shutdown();
				St.Win32InitDone = false;
			}
			if (St.RenderTarget) {
				((ID3D11RenderTargetView*)St.RenderTarget)->Release();
				St.RenderTarget = nullptr;
			}
			if (St.SwapChain) {
				((IDXGISwapChain*)St.SwapChain)->Release();
				St.SwapChain = nullptr;
			}
			if (St.DeviceContext) {
				((ID3D11DeviceContext*)St.DeviceContext)->Release();
				St.DeviceContext = nullptr;
			}
			if (St.Device) {
				((ID3D11Device*)St.Device)->Release();
				St.Device = nullptr;
			}
			if (St.Hwnd) {
				DestroyWindow((HWND)St.Hwnd);
				St.Hwnd = nullptr;
			}
			St.Kind = BackendNone;
		}
	}
}