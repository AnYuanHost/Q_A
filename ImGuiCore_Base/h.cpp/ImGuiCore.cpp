#include"ImGuiCore.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"

#include"imgui.h"
#include"ImGuiCoreBackend.h"

#include<Windows.h>
#include<cstring>
#include<map>
#include<string>

namespace Q_A {

	namespace ImGuiCoreDetail {

		// ===== 上下文句柄表 =====
		// 按设计方案「Core 库不是单例应用」：支持同时存在多个上下文，各自记录
		// 创建线程与帧内状态。句柄从 1 起单调递增，不复用（避免陈旧句柄误命中）。
		struct ContextEntry {
			ImGuiContext* Ctx;
			unsigned int OwnerThread;
			bool InFrame;			// 已 NewFrame 未 Render
			std::string Title;
			unsigned int Width;
			unsigned int Height;
			ImGuiCoreBackend::BackendState Backend;	// 真窗口后端（headless 时 Kind=None）
		};

		// 是否启用真窗口：环境变量 QI_GUI_WINDOW=1 或 Init 的 Domain[3] 非 0；
		// QI_GUI_HEADLESS=1 强制关闭（优先级最高，便于 CI/无桌面环境）。
		bool WantRealWindow(unsigned int DomainFlag)
		{
			char Buf[16] = { 0 };
			DWORD N = GetEnvironmentVariableA("QI_GUI_HEADLESS", Buf, (DWORD)sizeof(Buf));
			if (N > 0 && Buf[0] == '1') return false;
			N = GetEnvironmentVariableA("QI_GUI_WINDOW", Buf, (DWORD)sizeof(Buf));
			if (N > 0 && Buf[0] == '1') return true;
			return DomainFlag != 0;
		}

		std::map<unsigned int, ContextEntry> gContexts;
		unsigned int gNextHandle = 1;

		// 错误状态：码 + 文案（文案为静态字面量，不做生命周期管理）。
		unsigned int gLastErrorCode = 0;
		const char* gLastErrorText = "";

		void SetError(unsigned int Code, const char* Text)
		{
			gLastErrorCode = Code;
			gLastErrorText = (Text != nullptr) ? Text : "";
		}

		// 真窗口建后端失败时调用：记录到 stderr 但不设错误码
		// （回退 headless 属正常降级，不算调用失败）。
		void ClearBackendFellBack()
		{
			fprintf(stderr, "[IMGUI] real window backend unavailable; using headless\n");
		}

		void ClearError()
		{
			gLastErrorCode = 0;
			gLastErrorText = "";
		}

		// 域首参取句柄（UInt）；取不到返回 0。
		unsigned int DomainHandle(Element& Domain)
		{
			if (GetEleOrderSize(Domain) < 1) return 0;
			Element& H = GetEleOrder(Domain, 0);
			if (H.KeySpace == nullptr || H.Size != sizeof(unsigned int)) return 0;
			return GetUIntElement(H);
		}

		// 句柄 → 表项；不命中返回 nullptr。
		ContextEntry* FindContext(unsigned int Handle)
		{
			auto It = gContexts.find(Handle);
			return (It == gContexts.end()) ? nullptr : &It->second;
		}

		// INIT 前置：句柄有效 + 当前线程为拥有线程。
		ContextEntry* RequireOwned(unsigned int Handle)
		{
			ContextEntry* E = FindContext(Handle);
			if (E == nullptr) {
				SetError(1, "invalid handle");
				return nullptr;
			}
			if (E->OwnerThread != (unsigned int)GetCurrentThreadId()) {
				SetError(2, "owner thread mismatch");
				return nullptr;
			}
			return E;
		}

		// 输出流质料助手：Range 覆盖为长度 + NUL 的流。
		void MakeStream(const char* Text, Element& Out)
		{
			unsigned int Len = (unsigned int)std::strlen(Text) + 1;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Len;
			ResizeElementFunction(U, Out);
			memcpy_s(Out.KeySpace, Out.Size, Text, Len);
			ReleaseElementFunction(EmptyElement, U);
		}

		// Bool 型 Range 赋值：Range 为空则新建，否则就地改写。
		void PutBool(bool Value, Element& Range)
		{
			if (Range.KeySpace == nullptr || Range.Size != sizeof(bool)) {
				if (Range.KeySpace != nullptr) {
					ReleaseElementFunction(EmptyElement, Range);
				}
				NewBoolElementFunction(EmptyElement, Range);
			}
			GetBoolElement(Range) = Value;
		}

		// UInt 型 Range 赋值。
		void PutUInt(unsigned int Value, Element& Range)
		{
			if (Range.KeySpace == nullptr || Range.Size != sizeof(unsigned int)) {
				if (Range.KeySpace != nullptr) {
					ReleaseElementFunction(EmptyElement, Range);
				}
				NewUIntElementFunction(EmptyElement, Range);
			}
			GetUIntElement(Range) = Value;
		}

		// 建 headless 上下文的公共体（Init 与测试共用）：
		// CreateContext + SetCurrentContext + DisplaySize/DeltaTime +
		// BackendFlags(RendererHasTextures)。
		// 后者是 1.93 的硬要求：不声明则 NewFrame 因字体图集未建立而断言失败
		// （期一实测坑，见设计方案 E.1 校正）。
		ImGuiContext* CreateHeadlessContext(unsigned int Width, unsigned int Height)
		{
			ImGuiContext* Ctx = ImGui::CreateContext();
			if (Ctx == nullptr) {
				return nullptr;
			}
			ImGui::SetCurrentContext(Ctx);
			ImGuiIO& IO = ImGui::GetIO();
			IO.DisplaySize = ImVec2((float)Width, (float)Height);
			IO.DeltaTime = 1.0f / 60.0f;
			IO.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
			return Ctx;
		}

		// 释放上下文：先摘除当前上下文指针再 DestroyContext，
		// 保证多实例交替使用时 GImGui 不指向已释放对象。
		void DestroyHeadlessContext(ImGuiContext* Ctx)
		{
			if (Ctx == nullptr) {
				return;
			}
			if (ImGui::GetCurrentContext() == Ctx) {
				ImGui::SetCurrentContext(nullptr);
			}
			ImGui::DestroyContext(Ctx);
		}
	}

	using namespace ImGuiCoreDetail;

	// ===== 版本探针 =====
	bool ImGuiCoreVersionFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		MakeStream("imgui-core/0.2", Range);
		return true;
	}

	// ===== ImGuiInit =====
	// Domain = {宽 UInt, 高 UInt, 标题 String(可省)}；Range = 句柄 UInt（失败 0）。
	bool ImGuiInitFunction(Element& Domain, Element& Range)
	{
		ClearError();

		unsigned int Width = 1280;
		unsigned int Height = 720;
		std::string Title = "Q_A ImGui";
		if (GetEleOrderSize(Domain) >= 1 && GetEleOrder(Domain, 0).KeySpace != nullptr &&
			GetEleOrder(Domain, 0).Size == sizeof(unsigned int)) {
			Width = GetUIntElement(GetEleOrder(Domain, 0));
		}
		if (GetEleOrderSize(Domain) >= 2 && GetEleOrder(Domain, 1).KeySpace != nullptr &&
			GetEleOrder(Domain, 1).Size == sizeof(unsigned int)) {
			Height = GetUIntElement(GetEleOrder(Domain, 1));
		}
		if (GetEleOrderSize(Domain) >= 3 && GetEleOrder(Domain, 2).KeySpace != nullptr &&
			GetEleOrder(Domain, 2).Size > 1) {
			// 标题按 GBK 字节流原样收下（本库不做编码转换，仅作诊断标识）。
			Title.assign(GetEleOrder(Domain, 2).KeySpace,
				GetEleOrder(Domain, 2).Size - 1);
		}

		// 已有同名窗口则失败（设计方案 C.2）。
		for (const auto& KV : gContexts) {
			if (KV.second.Title == Title) {
				SetError(4, "context with same title already exists");
				PutUInt(0, Range);
				return true;
			}
		}

		// 真窗口分支：域名[3] 非 0 或 QI_GUI_WINDOW=1 时启用；失败回退 headless。
		unsigned int DomainFlag = 0;
		if (GetEleOrderSize(Domain) >= 4 && GetEleOrder(Domain, 3).KeySpace != nullptr &&
			GetEleOrder(Domain, 3).Size == sizeof(unsigned int)) {
			DomainFlag = GetUIntElement(GetEleOrder(Domain, 3));
		}
		bool UseWindow = WantRealWindow(DomainFlag);

		ImGuiContext* Ctx = nullptr;
		ImGuiCoreBackend::BackendState Backend;

		if (UseWindow) {
			Ctx = ImGui::CreateContext();
			if (Ctx != nullptr) {
				ImGui::SetCurrentContext(Ctx);
				// 真窗口：CreateWindowBackend 内部完成 Win32/DX11 后端 Init，
				// 含 HARDWARE -> WARP 降级；全失败则不接后端、回退 headless。
				if (!ImGuiCoreBackend::CreateWindowBackend(Width, Height, Title.c_str(), Backend)) {
					ClearBackendFellBack();
					Backend.Kind = ImGuiCoreBackend::BackendNone;
					// 回退 headless（不删上下文，只补基础 IO）
					ImGuiIO& IO = ImGui::GetIO();
					IO.DisplaySize = ImVec2((float)Width, (float)Height);
					IO.DeltaTime = 1.0f / 60.0f;
					IO.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
				}
			}
		}
		else {
			Ctx = CreateHeadlessContext(Width, Height);
		}

		if (Ctx == nullptr) {
			SetError(4, "CreateContext failed");
			PutUInt(0, Range);
			return true;
		}

		unsigned int Handle = gNextHandle++;
		ContextEntry Entry;
		Entry.Ctx = Ctx;
		Entry.OwnerThread = (unsigned int)GetCurrentThreadId();
		Entry.InFrame = false;
		Entry.Title = Title;
		Entry.Width = Width;
		Entry.Height = Height;
		Entry.Backend = Backend;
		gContexts[Handle] = Entry;

		PutUInt(Handle, Range);
		return true;
	}

	// ===== ImGuiDestroy =====
	bool ImGuiDestroyFunction(Element& Domain, Element& Range)
	{
		ClearError();
		unsigned int Handle = DomainHandle(Domain);
		ContextEntry* E = RequireOwned(Handle);
		if (E == nullptr) {
			PutBool(false, Range);
			return true;
		}
		// 真窗口：先释放后端（含 Win32/DX11 后端 Shutdown），再销毁上下文。
		// DestroyWindowBackend 幂等，headless 时是空操作。
		if (E->Backend.Kind != ImGuiCoreBackend::BackendNone) {
			ImGuiCoreBackend::DestroyWindowBackend(E->Backend);
		}
		DestroyHeadlessContext(E->Ctx);
		gContexts.erase(Handle);
		PutBool(true, Range);
		return true;
	}

	// ===== ImGuiIsValid =====
	bool ImGuiIsValidFunction(Element& Domain, Element& Range)
	{
		ClearError();
		unsigned int Handle = DomainHandle(Domain);
		PutBool(FindContext(Handle) != nullptr, Range);
		return true;
	}

	// ===== ImGuiNewFrame =====
	bool ImGuiNewFrameFunction(Element& Domain, Element& Range)
	{
		ClearError();
		unsigned int Handle = DomainHandle(Domain);
		ContextEntry* E = RequireOwned(Handle);
		if (E == nullptr) {
			PutBool(false, Range);
			return true;
		}
		// 未 Render 再 NewFrame：明确失败、不崩（设计方案 E.1 用例 11）。
		if (E->InFrame) {
			SetError(3, "NewFrame without Render");
			PutBool(false, Range);
			return true;
		}
		// 多实例交替：先切到本句柄的上下文（1.93 GetIO 不再收 context 参数）。
		ImGui::SetCurrentContext(E->Ctx);
		if (E->Backend.Kind != ImGuiCoreBackend::BackendNone) {
			// 真窗口：先泵消息（用户关窗则本帧失败），再走后端 NewFrame。
			// DisplaySize 由 Win32 后端维护，此处不可覆盖。
			if (!ImGuiCoreBackend::PumpMessages(E->Backend)) {
				SetError(5, "window closed by user");
				fprintf(stderr, "[IMGUI] NewFrame: pump failed (hwnd=%p kind=%u quit=%d)\n",
					E->Backend.Hwnd, E->Backend.Kind,
					E->Backend.QuitRequested ? 1 : 0);
				fflush(stderr);
				PutBool(false, Range);
				return true;
			}
			ImGuiCoreBackend::NewFrame(E->Backend);
		}
		else {
			ImGuiIO& IO = ImGui::GetIO();
			IO.DisplaySize = ImVec2((float)E->Width, (float)E->Height);
			IO.DeltaTime = 1.0f / 60.0f;
			IO.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
		}
		ImGui::NewFrame();
		E->InFrame = true;
		PutBool(true, Range);
		return true;
	}

	// ===== ImGuiRender =====
	bool ImGuiRenderFunction(Element& Domain, Element& Range)
	{
		ClearError();
		unsigned int Handle = DomainHandle(Domain);
		ContextEntry* E = RequireOwned(Handle);
		if (E == nullptr) {
			PutBool(false, Range);
			return true;
		}
		if (!E->InFrame) {
			SetError(3, "Render without NewFrame");
			PutBool(false, Range);
			return true;
		}
		ImGui::SetCurrentContext(E->Ctx);
		ImGui::Render();
		// 真窗口：Present 本帧（headless 不呈现，只产出 DrawData）。
		if (E->Backend.Kind != ImGuiCoreBackend::BackendNone) {
			ImGuiCoreBackend::RenderDrawData(E->Backend);
		}
		E->InFrame = false;
		PutBool(true, Range);
		return true;
	}

// ==========================================================================
	// 期三新增原语（设计方案 C.4-C.6：窗口 / 控件 / 布局 / 帧统计）
	//
	// 共同约定：
	//   - 全部前置 FRAME（已 NewFrame 未 Render）；违反写错误码 3、返回 false。
	//   - Domain 首参恒为句柄 UInt，第二参起为参数。
	//   - 字符串参数按「长度 + NUL」流读取（与 MakeStream 对称）。
	// ==========================================================================

	namespace ImGuiCoreDetail {

		// FRAME 前置：句柄有效 + 拥有线程 + 处于帧内。失败返回 nullptr。
		ContextEntry* RequireFrame(unsigned int Handle)
		{
			ContextEntry* E = RequireOwned(Handle);
			if (E == nullptr) return nullptr;
			if (!E->InFrame) {
				SetError(3, "not in frame (call ImGuiNewFrame first)");
				return nullptr;
			}
			ImGui::SetCurrentContext(E->Ctx);
			return E;
		}

		// 取第 Idx 个参数为字符串（长度+NUL 流）。缺失返回空串。
		std::string DomainString(Element& Domain, unsigned int Idx)
		{
			if (GetEleOrderSize(Domain) <= Idx) return std::string();
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			return std::string(E.KeySpace, E.Size);
		}

		// 取第 Idx 个参数为 UInt。缺失返回 Default。
		unsigned int DomainUInt(Element& Domain, unsigned int Idx, unsigned int Default)
		{
			if (GetEleOrderSize(Domain) <= Idx) return Default;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size != sizeof(unsigned int)) return Default;
			return GetUIntElement(E);
		}

		// 取第 Idx 个参数为 Int（有符号）。
		int DomainInt(Element& Domain, unsigned int Idx, int Default)
		{
			if (GetEleOrderSize(Domain) <= Idx) return Default;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size != sizeof(int)) return Default;
			return *(int*)E.KeySpace;
		}

		// 取第 Idx 个参数为 Double。缺失返回 Default。
		double DomainDouble(Element& Domain, unsigned int Idx, double Default)
		{
			if (GetEleOrderSize(Domain) <= Idx) return Default;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size != sizeof(double)) return Default;
			return *(double*)E.KeySpace;
		}

		// 取第 Idx 个参数为 Bool。
		bool DomainBool(Element& Domain, unsigned int Idx, bool Default)
		{
			if (GetEleOrderSize(Domain) <= Idx) return Default;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size != sizeof(unsigned int)) return Default;
			return GetUIntElement(E) != 0;
		}

		// 输出 Int。
		void PutInt(int Value, Element& Range)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)Value;
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, Range.Size, &Value, sizeof(int));
			ReleaseElementFunction(EmptyElement, U);
		}

		// 输出 Double。
		void PutDouble(double Value, Element& Range)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)sizeof(double);
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, Range.Size, &Value, sizeof(double));
			ReleaseElementFunction(EmptyElement, U);
		}
	}

	using namespace ImGuiCoreDetail;

	bool ImGuiBeginFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Title = DomainString(Domain, 1);
		bool Visible = ImGui::Begin(Title.c_str());
		PutBool(Visible, Range);
		return true;
	}

	bool ImGuiEndFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::End();
		PutBool(true, Range);
		return true;
	}

	bool ImGuiSetNextSizeFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		float W = (float)DomainUInt(Domain, 1, 0);
		float H = (float)DomainUInt(Domain, 2, 0);
		if (W > 0.0f && H > 0.0f) ImGui::SetNextWindowSize(ImVec2(W, H));
		PutBool(true, Range);
		return true;
	}

	bool ImGuiTextFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::TextUnformatted(DomainString(Domain, 1).c_str());
		PutBool(true, Range);
		return true;
	}

	bool ImGuiTextFmtFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		// 格式串 + 单个 Double 值；多值格式化留待脚本层组合。
		ImGui::Text(DomainString(Domain, 1).c_str(), DomainDouble(Domain, 2, 0.0));
		PutBool(true, Range);
		return true;
	}

	bool ImGuiButtonFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		float W = (float)DomainUInt(Domain, 2, 0);
		float H = (float)DomainUInt(Domain, 3, 0);
		std::string Label = DomainString(Domain, 1);
		bool Clicked = (W > 0.0f && H > 0.0f)
			? ImGui::Button(Label.c_str(), ImVec2(W, H))
			: ImGui::Button(Label.c_str());
		PutBool(Clicked, Range);
		return true;
	}

	bool ImGuiInputTextFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { MakeStream("", Range); return false; }
		std::string Label = DomainString(Domain, 1);
		std::string Init = DomainString(Domain, 2);
		unsigned int Cap = DomainUInt(Domain, 3, 256);
		if (Cap < 1) Cap = 1;
		if (Cap > 65536) Cap = 65536;
		std::vector<char> Buf(Cap + 1, 0);
		size_t Copy = Init.size() < Cap ? Init.size() : Cap;
		if (Copy) memcpy_s(Buf.data(), Cap, Init.data(), Copy);
		// 回车提交时返回该帧内容；未提交返回空串
		if (ImGui::InputText(Label.c_str(), Buf.data(), Cap + 1,
			ImGuiInputTextFlags_EnterReturnsTrue)) {
			MakeStream(Buf.data(), Range);
		}
		else {
			MakeStream("", Range);
		}
		return true;
	}

	bool ImGuiCheckboxFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		bool V = DomainBool(Domain, 2, false);
		ImGui::Checkbox(DomainString(Domain, 1).c_str(), &V);
		PutBool(V, Range);
		return true;
	}

	bool ImGuiSliderIntFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutInt(0, Range); return false; }
		int V = DomainInt(Domain, 2, 0);
		int Lo = DomainInt(Domain, 3, 0);
		int Hi = DomainInt(Domain, 4, 100);
		ImGui::SliderInt(DomainString(Domain, 1).c_str(), &V, Lo, Hi);
		PutInt(V, Range);
		return true;
	}

	bool ImGuiSliderFloatFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutDouble(0.0, Range); return false; }
		float V = (float)DomainDouble(Domain, 2, 0.0);
		float Lo = (float)DomainDouble(Domain, 3, 0.0);
		float Hi = (float)DomainDouble(Domain, 4, 1.0);
		ImGui::SliderFloat(DomainString(Domain, 1).c_str(), &V, Lo, Hi);
		PutDouble((double)V, Range);
		return true;
	}

	bool ImGuiSeparatorFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::Separator();
		PutBool(true, Range);
		return true;
	}

	bool ImGuiSameLineFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		double Gap = DomainDouble(Domain, 1, -1.0);
		if (Gap < 0.0) ImGui::SameLine();
		else ImGui::SameLine((float)Gap);
		PutBool(true, Range);
		return true;
	}

	bool ImGuiIndentFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::Indent((float)DomainDouble(Domain, 1, 0.0));
		PutBool(true, Range);
		return true;
	}

	bool ImGuiTreeFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		bool Open = ImGui::TreeNode(DomainString(Domain, 1).c_str());
		PutBool(Open, Range);
		return true;
	}

	bool ImGuiTreePopFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::TreePop();
		PutBool(true, Range);
		return true;
	}

	// 帧统计：取「上一帧」Render 后的绘制统计（本帧尚未 Render，故为上一帧）。
	// 首帧无上一帧 → 全 0。Range = {帧号, 顶点数, 索引数, CmdList 数}。
	bool ImGuiFrameStatsFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { return false; }
		ImDrawData* DD = ImGui::GetDrawData();
		unsigned int FrameNo = (unsigned int)ImGui::GetFrameCount();
		bool Valid = (DD != nullptr && DD->Valid);
		unsigned int Vtx = Valid ? (unsigned int)DD->TotalVtxCount : 0u;
		unsigned int Idx = Valid ? (unsigned int)DD->TotalIdxCount : 0u;
		unsigned int Cmd = Valid ? (unsigned int)DD->CmdLists.Size : 0u;
		// 建 4 槽序：先把 UInt 置为元素个数，再 UIntNewElementOrderFunction
		// （与测试/内核同款范式：GetUIntElement(U)=N 后建序，再逐槽 |= 赋值）。
		unsigned int Vals[4] = { FrameNo, Vtx, Idx, Cmd };
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int i = 0; i < 4; i++) {
			Element V;
			NewUIntElementFunction(EmptyElement, V);
			GetUIntElement(V) = Vals[i];
			GetEleOrder(Range, i) |= V;
		}
		return true;
	}

	unsigned int ImGuiCoreLastErrorCode()
	{
		return gLastErrorCode;
	}

	const char* ImGuiCoreLastErrorText()
	{
		return gLastErrorText;
	}
}

extern "C" {
	// 期二最小原语集：Domain/Range 集合按设计方案 C 节收紧为
	// ElementOrderSet（序）+ NullElementSet（任意）——句柄/尺寸/标题都在元素序里。
	__declspec(dllexport) Q_A::Map ImGuiCoreVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::ImGuiCoreVersionFunction);
	__declspec(dllexport) Q_A::Map ImGuiInit(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInitFunction);
	__declspec(dllexport) Q_A::Map ImGuiDestroy(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiDestroyFunction);
	__declspec(dllexport) Q_A::Map ImGuiIsValid(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiIsValidFunction);
	__declspec(dllexport) Q_A::Map ImGuiNewFrame(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiNewFrameFunction);
	__declspec(dllexport) Q_A::Map ImGuiRender(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiRenderFunction);
	// 期三新增 16 条
	__declspec(dllexport) Q_A::Map ImGuiBegin(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiBeginFunction);
	__declspec(dllexport) Q_A::Map ImGuiEnd(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiEndFunction);
	__declspec(dllexport) Q_A::Map ImGuiSetNextSize(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiSetNextSizeFunction);
	__declspec(dllexport) Q_A::Map ImGuiText(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTextFunction);
	__declspec(dllexport) Q_A::Map ImGuiTextFmt(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTextFmtFunction);
	__declspec(dllexport) Q_A::Map ImGuiButton(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiButtonFunction);
	__declspec(dllexport) Q_A::Map ImGuiInputText(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInputTextFunction);
	__declspec(dllexport) Q_A::Map ImGuiCheckbox(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiCheckboxFunction);
	__declspec(dllexport) Q_A::Map ImGuiSliderInt(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiSliderIntFunction);
	__declspec(dllexport) Q_A::Map ImGuiSliderFloat(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiSliderFloatFunction);
	__declspec(dllexport) Q_A::Map ImGuiSeparator(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiSeparatorFunction);
	__declspec(dllexport) Q_A::Map ImGuiSameLine(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiSameLineFunction);
	__declspec(dllexport) Q_A::Map ImGuiIndent(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiIndentFunction);
	__declspec(dllexport) Q_A::Map ImGuiTree(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTreeFunction);
	__declspec(dllexport) Q_A::Map ImGuiTreePop(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTreePopFunction);
	__declspec(dllexport) Q_A::Map ImGuiFrameStats(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiFrameStatsFunction);
}