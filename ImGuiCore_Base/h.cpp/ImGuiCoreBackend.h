// ==========================================================================
// 真窗口后端（Win32 + D3D11）—— 设计方案 A4 / C.8
//
// 用途：为 ImGuiInit 提供「真窗口」路径。默认仍走 headless（主回归手段，
//       无 GPU/无桌面也能跑）；真窗口需显式开启：
//         - 环境变量 QI_GUI_WINDOW=1，或
//         - 调用 ImGuiInit 时 Domain[4] 传 UInt 非 0
//       且置 QI_GUI_HEADLESS=1 可强制 headless（覆盖以上两者）。
//
// 降级链（方案 C.8）：D3D11 硬件 → 失败回退 WARP → 再失败 ImGuiInit 返回失败，
//       写错误码 4，**进程不崩、不抛异常**。
//
// 关键约束（期一实测）：GImGui 是普通全局变量、非 thread_local，故本文件
//       不做任何跨线程操作；窗口消息泵只在拥有线程的 TickFrame 里泵一次。
// ==========================================================================
#pragma once

namespace Q_A {
	namespace ImGuiCoreBackend {

		// 后端种类（与质性 Q_BackendKind 一致）
		enum : unsigned int {
			BackendNone = 0,	// 纯 headless（无 Win32/D3D11）
			BackendWarp = 1,	// 软件光栅（D3D_DRIVER_TYPE_WARP）
			BackendHardware = 2,// 硬件（D3D_DRIVER_TYPE_HARDWARE）
		};

		struct BackendState {
			unsigned int Kind = BackendNone;
			void* Hwnd = nullptr;			// HWND
			void* Device = nullptr;			// ID3D11Device*
			void* DeviceContext = nullptr;	// ID3D11DeviceContext*
			void* SwapChain = nullptr;		// IDXGISwapChain*
			void* RenderTarget = nullptr;	// ID3D11RenderTargetView*
			unsigned int Width = 0;
			unsigned int Height = 0;
			bool Win32InitDone = false;
			bool Dx11InitDone = false;
			bool QuitRequested = false;
		};

		// 尝试建真窗口 + D3D11。成功返回 true 并填 Out。
		// 失败时 Out.Kind 保持 BackendNone，调用方应回退 headless 或明确失败。
		bool CreateWindowBackend(unsigned int Width, unsigned int Height,
			const char* Title, BackendState& Out);

		// 泵一次窗口消息；返回 false 表示用户请求关闭（WM_QUIT/WM_CLOSE）。
		bool PumpMessages(BackendState& St);

		// 新建一帧：Win32 后端 NewFrame + D3D11 后端 NewFrame。
		void NewFrame(BackendState& St);

		// 渲染上一帧并 Present。
		void RenderDrawData(BackendState& St);

		// 释放全部后端资源（幂等）。
		void DestroyWindowBackend(BackendState& St);
	}
}