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
			// 控件跨帧状态：Checkbox 的勾选态、Slider 的当前值。
			// imgui 的这类控件靠「调用方持有的变量」维持状态；而脚本驱动路径
			// 每帧都从 Domain 重新取初值，若用栈上临时变量，状态会被每帧重置
			// （表现为点击命中 hov=1 但输出恒等于初值、永不翻转）。
			// 故按 (控件类型, 标签) 记忆在上下文里，等价于调用方的持久变量。
			std::map<std::string, bool> CheckStates;
			std::map<std::string, float> SliderIntStates;
			std::map<std::string, float> SliderFloatStates;
			// 画布原点：DrawLayer 记下区域左上角，后续 DrawLine/DrawCircle…
			// 的坐标都相对它。没有这个原点，调用方就得每处自己算屏幕坐标，
			// 而屏幕坐标依赖窗口位置/滚动——完全不可控。
			float CanvasOx = 0.0f;
			float CanvasOy = 0.0f;
			float CanvasW = 0.0f;
			float CanvasH = 0.0f;
			// 画布输入快照：由 DrawLayer（帧内、InvisibleButton 求值之后）
			// 采集，CanvasInput 只读它。
			//
			// **为什么必须这样做**：UI 树是「建树(BuildPage) → 渲染(RenderTree)」
			// 两段式，绘图原语在**渲染阶段**执行；而 CanvasInput 是脚本在建树
			// 阶段调用的——那时没有 NewFrame，RequireFrame 直接失败，
			// 交互代码一次都没跑过。表现是滚轮缩放/拖动平移/点选全部无效，
			// 且「逐帧重建」也救不了（时机不对，不是频率问题）。
			bool InHovered = false;
			bool InClicked = false;
			bool InDown = false;
			// 点击手势跟踪：按下时记下起点，松开时若总位移小于阈值才判为点击。
			// 只看「本帧按下」是不够的——拖拽也是从按下开始，那一帧同样满足
			// 「按下 + hovered」，于是拖动整张图会顺手选中起点附近的节点。
			// （实测 --drag 平移时 sel 从 0 变成 65603。）
			bool GestActive = false;
			double GestX = 0.0;
			double GestY = 0.0;
			double InMx = 0.0;
			double InMy = 0.0;
			double InDragX = 0.0;
			double InDragY = 0.0;
			double InWheel = 0.0;
			bool InValid = false;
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

		// 加载中文字体。
		// 为什么必须做：ImGui 内置的默认字体只有 ASCII，知识库名、对象名、
		// 面板标题全是中文——不装中文字体时这些字会被画成 '?' 或者全部塌成
		// 同一个替代字形，界面看着「有内容」但一个字都读不出来。
		// 依次尝试系统里的中文字体；都没有就返回 false（渲染继续，只是中文
		// 显示不了），不静默假装成功。
		//
		// 不传 GlyphRanges：ImGui 1.93 改成按需动态加载字形，
		// GetGlyphRangesChinese* 已被 IMGUI_DISABLE_OBSOLETE_FUNCTIONS 去掉。
		// 硬传范围反而会把图集撑到几万个字形。
		bool LoadCjkFont(ImGuiIO& IO)
	{
		static const char* Candidates[] = {
			"C:\\Windows\\Fonts\\msyh.ttc",		// 微软雅黑
			"C:\\Windows\\Fonts\\msyhl.ttc",
			"C:\\Windows\\Fonts\\simhei.ttf",	// 黑体
			"C:\\Windows\\Fonts\\simsun.ttc",	// 宋体
			"C:\\Windows\\Fonts\\Deng.ttf",		// 等线
		};
		ImFontConfig Cfg;
		Cfg.PixelSnapH = true;
		for (const char* Path : Candidates) {
			if (GetFileAttributesA(Path) == INVALID_FILE_ATTRIBUTES) continue;
			ImFont* F = IO.Fonts->AddFontFromFileTTF(Path, 16.0f, &Cfg);
			if (F != nullptr) {
				// **必须设 FontDefault**：CreateContext 已自动 AddFontDefault()
				// 把内置字体放进 Fonts[0]，这里只是追加成 Fonts[1]。
				// 绘制取的是 IO.FontDefault（默认即 Fonts[0]，只有 ASCII），
				// 不设这一行就等于「字体加载成功但从未被用」——症状是
				// 日志打出 font: msyh.ttc 而界面上每个汉字都是 '?'。
				IO.FontDefault = F;
				fprintf(stderr, "[IMGUI] font: %s (default)%c", Path, 10);
				fflush(stderr);
				return true;
			}
		}
		fprintf(stderr, "[IMGUI] font: no CJK font found, Chinese will not render%c", 10);
		fflush(stderr);
		return false;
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
			LoadCjkFont(IO);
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
				LoadCjkFont(IO);
			}
			else {
				// 后端已在 Init 里建过默认图集，这里换成中文字体。
				// 换字体必须在建纹理之前，由后端下一帧重建图集。
				LoadCjkFont(ImGui::GetIO());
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
		// 宽度必须两种都接受：
		//   1 字节 = 引擎的 Bool 约定（BoolSet 要求 Size==sizeof(bool)，
		//            NewBoolElementFunction/MakeBoolE 产出的都是 1 字节，
		//            全仓千余处调用走这条）
		//   4 字节 = UInt 写法（测试与部分调用方用 MakeUIntE(1) 表达真值）
		// 旧实现只认 4 字节（应是从 DomainUInt 复制时漏改），导致引擎规范产出的
		// 1 字节 Bool 一律被判缺失、静默回落 Default —— Checkbox 的初值永远不生效。
		bool DomainBool(Element& Domain, unsigned int Idx, bool Default)
		{
			if (GetEleOrderSize(Domain) <= Idx) return Default;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr) return Default;
			if (E.Size == sizeof(bool)) return GetBoolElement(E);
			if (E.Size == sizeof(unsigned int)) return GetUIntElement(E) != 0;
			return Default;
		}

		// 输出 Int。
		// 注意：ResizeElementFunction 是把 Domain 的 UInt 当**长度**用（Range.Size = 该值，
		// 并分配同等字节）。这里必须先填 sizeof(int)，再把值 memcpy 进去；
		// 若误把「要输出的值」填进 U，Range 的长度就会变成那个值本身
		// （例如输出 53 就分配 53 字节），调用方按 Size==sizeof(int) 判类型时全部落空。
		void PutInt(int Value, Element& Range)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)sizeof(int);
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

		// 可选参数（后加，保持旧调用兼容）：
		//   [2] 标志 UInt：bit0=全屏固定窗口（无标题栏/不可移动/不可缩放）
		//   [3] X UInt      [4] Y UInt
		//   [5] 宽 UInt     [6] 高 UInt
		// 为什么需要这些：Panel 在 ImGui 里就是「一个窗口」。
		// 一个界面若有多个 Panel 而都不定位，它们会各自开窗并叠在同一处，
		// 用户看到的就是「只有一个默认窗口」——这不是样式问题，是布局模型问题。
		// 复刻前端的侧栏+主区，必须能指定位置与尺寸。
		unsigned int Flags = DomainUInt(Domain, 2, 0);
		unsigned int PX = DomainUInt(Domain, 3, UINT_MAX);
		unsigned int PY = DomainUInt(Domain, 4, UINT_MAX);
		unsigned int PW = DomainUInt(Domain, 5, 0);
		unsigned int PH = DomainUInt(Domain, 6, 0);

		ImGuiIO& IO = ImGui::GetIO();

		if (Flags & 1) {
			// 全屏固定窗口：顶左 + 铺满 DisplaySize，
			// 去标题栏/移动/缩放/背景暗化，等价于「应用主窗口」。
			ImGui::SetNextWindowPos(ImVec2(
				PX == UINT_MAX ? 0.0f : (float)PX,
				PY == UINT_MAX ? 0.0f : (float)PY));
			ImGui::SetNextWindowSize(ImVec2(
				PW > 0 ? (float)PW : IO.DisplaySize.x,
				PH > 0 ? (float)PH : IO.DisplaySize.y));
			ImGuiWindowFlags WF =
				ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_NoBringToFrontOnFocus;
			// **不能带 NoScrollbar / NoScrollWithMouse**。
			// ImGui 在窗口内容超出可视高度且不可滚动时会置 window->SkipItems，
			// 而子窗口/表格一旦读到 SkipItems 就直接不画：
			//   BeginTableEx 第一行就是 if (outer_window->SkipItems) return false;
			// 症状是「第一帧画得好好的、第二帧起整页从 604 节点塌到 27」——
			// 因为第一帧内容还没超出（布局未收敛），第二帧超出了就被判裁剪。
			// 允许滚动后内容再多也只是滚动条，不再丢内容。
			// 内边距归零：前端的 padding 由各处显式给，窗口自己再加一层会让
			// 264px 侧栏实际变窄、右边界对不齐。
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			bool Visible = ImGui::Begin(Title.c_str(), nullptr, WF);
			ImGui::PopStyleVar();
			PutBool(Visible, Range);
			return true;
		}

		// 未指定尺寸时给一个兜底，否则窗口自适应会缩到 ~32x35，
		// 控件布局矩形落在窗口外，鼠标命中失败（位置对、按下态对，hovered 却为 0）。
		float WW = (PW > 0) ? (float)PW : IO.DisplaySize.x * 0.6f;
		float WH = (PH > 0) ? (float)PH : IO.DisplaySize.y * 0.6f;
		if (WW < 320.0f) WW = 320.0f;
		if (WH < 200.0f) WH = 200.0f;
		if (PX != UINT_MAX || PY != UINT_MAX) {
			ImGui::SetNextWindowPos(ImVec2(
				PX == UINT_MAX ? 0.0f : (float)PX,
				PY == UINT_MAX ? 0.0f : (float)PY), ImGuiCond_Once);
		}
		ImGui::SetNextWindowSize(ImVec2(WW, WH), ImGuiCond_Once);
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
		std::string Label = DomainString(Domain, 1);
		// 跨帧持久态：首见时用 Domain 的初值，之后沿用上一帧的结果。
		auto It = E->CheckStates.find(Label);
		bool V;
		if (It == E->CheckStates.end()) {
			V = DomainBool(Domain, 2, false);
			E->CheckStates[Label] = V;
		}
		else V = It->second;
		ImGui::Checkbox(Label.c_str(), &V);
		E->CheckStates[Label] = V;
		PutBool(V, Range);
		return true;
	}

	bool ImGuiSliderIntFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutInt(0, Range); return false; }
		int V = 0;
		int Lo = DomainInt(Domain, 3, 0);
		int Hi = DomainInt(Domain, 4, 100);
		std::string SLabel = DomainString(Domain, 1);
		// 跨帧持久态（理由同 Checkbox）：首见取 Domain 当前值，之后沿用上帧结果。
		auto ItS = E->SliderIntStates.find(SLabel);
		if (ItS == E->SliderIntStates.end()) {
			V = DomainInt(Domain, 2, 0);
			E->SliderIntStates[SLabel] = (float)V;
		}
		else V = (int)ItS->second;
		ImGui::SliderInt(SLabel.c_str(), &V, Lo, Hi);
		E->SliderIntStates[SLabel] = (float)V;
		PutInt(V, Range);
		return true;
	}

	bool ImGuiSliderFloatFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutDouble(0.0, Range); return false; }
		float V = 0.0f;
		float Lo = (float)DomainDouble(Domain, 3, 0.0);
		float Hi = (float)DomainDouble(Domain, 4, 1.0);
		std::string FLabel = DomainString(Domain, 1);
		// 跨帧持久态（理由同 Checkbox / SliderInt）。
		auto ItF = E->SliderFloatStates.find(FLabel);
		if (ItF == E->SliderFloatStates.end()) {
			V = (float)DomainDouble(Domain, 2, 0.0);
			E->SliderFloatStates[FLabel] = V;
		}
		else V = ItF->second;
		ImGui::SliderFloat(FLabel.c_str(), &V, Lo, Hi);
		E->SliderFloatStates[FLabel] = V;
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

	// ===== 布局与表格控件（期七十七新增：前端迁移必需）=====
	// 为什么这四个是硬门槛：前端 workspace-browse / kbase.objects 全靠表格；
	// 插件面板靠标签页；IDE 三栏靠分割器；长列表靠滚动区。没有它们，
	// 界面库只能画静态骨架，无法替代任何真实面板。

	// Table：Domain = {handle, 表名, 列数, flags}
	//   flags bit0=边框 bit1=行条纹 bit2=可调列宽
	bool ImGuiTableFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Id = DomainString(Domain, 1);
		unsigned int Cols = DomainUInt(Domain, 2, 1);
		unsigned int Flags = DomainUInt(Domain, 3, 3);
		if (Cols == 0) Cols = 1;
		if (Cols > 64) Cols = 64;
		float io_outer_w = ImGui::GetIO().DisplaySize.x * 0.9f;
		if (io_outer_w < 320.0f) io_outer_w = 320.0f;
		// 高度：域[4] 显式给出时用它的绝对值（用于行数已知的表，必须容纳
		// 全部行——表格自己不滚动，超出部分直接被裁掉）；否则占满剩余。
		float WantH = (float)DomainDouble(Domain, 4, 0.0);
		float io_outer_h = WantH > 0.0f ? WantH
			: ImGui::GetIO().DisplaySize.y * 0.6f;
		if (io_outer_h < 60.0f) io_outer_h = 60.0f;
		ImGuiTableFlags F = 0;
		if (Flags & 1) F |= ImGuiTableFlags_Borders;
		if (Flags & 2) F |= ImGuiTableFlags_RowBg;
		if (Flags & 4) F |= ImGuiTableFlags_Resizable;
		// **绝对不要加 ScrollX/ScrollY**。
		// 那会让 BeginTableEx 走 use_child_window 分支，并在
		//   if (use_child_window && IsClippedEx(outer_rect,0) && !measuring)
		//       return false;
		// 处早退 —— 表格在子区里一旦超出可视高度就被判「被裁剪」，
		// 于是第一帧成功、第二帧起 begin=0，整页从 604 节点塌到 27。
		// 外层子区（ScrollRegion）已经有滚动条，表格自己不需要再滚。
		F |= ImGuiTableFlags_SizingFixedFit;
		ImVec2 Outer(io_outer_w, WantH > 0.0f ? io_outer_h : 0.0f);
		bool Ok = ImGui::BeginTable(Id.c_str(), (int)Cols, F, Outer);
		// 必须显式声明列：只用 BeginTable 的 columns_count 而不 SetupColumn 时，
		// TableNextColumn 会把「列宽未定」当成需要重新布局，
		// 导致第二帧 BeginTable 因同 ID 的旧表未清理而返回 false
		// （实测：frame0 begin=1，frame1 起 begin=0，整页从 604 节点塌到 27）。
		if (Ok) {
			for (unsigned int C = 0; C < Cols; C++) {
				ImGui::TableSetupColumn("##c", ImGuiTableColumnFlags_WidthStretch);
			}
			// 不加 TableHeadersRow：数据本身已带表头行（FromTable 的首行），
			// 再画一行表头会变成两条表头。
		}
		PutBool(Ok, Range);
		return true;
	}

	bool ImGuiEndTableFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::EndTable();
		PutBool(true, Range);
		return true;
	}

	// TableNextRow：Domain = {handle}，结束当前行并开新行
	bool ImGuiTableNextRowFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::TableNextRow();
		PutBool(true, Range);
		return true;
	}

	// TableNextCol：Domain = {handle}，把光标移到下一列
	bool ImGuiTableNextColFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::TableNextColumn();
		PutBool(true, Range);
		return true;
	}

	// Tabs：Domain = {handle, 标签栏名}。返回 true 表示栏已开，可继续 BeginTab
	bool ImGuiBeginTabBarFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Id = DomainString(Domain, 1);
		if (Id.empty()) Id = "##tabs";
		bool Ok = ImGui::BeginTabBar(Id.c_str());
		PutBool(Ok, Range);
		return true;
	}

	bool ImGuiEndTabBarFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::EndTabBar();
		PutBool(true, Range);
		return true;
	}

	// 单个标签页：Domain = {handle, 标签名}。返回 true 表示该页被选中（可画内容）
	bool ImGuiBeginTabItemFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		bool Open = ImGui::BeginTabItem(DomainString(Domain, 1).c_str());
		PutBool(Open, Range);
		return true;
	}

	bool ImGuiEndTabItemFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::EndTabItem();
		PutBool(true, Range);
		return true;
	}

	// Splitter：Domain = {handle, 轴(0=横 1=纵), 厚度, 长度}
	// 用 InvisibleButton + IsItemActive 自绘，因为 ImGui 无内置 splitter。
	bool ImGuiSplitterFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		unsigned int Axis = DomainUInt(Domain, 1, 0);
		float Thick = (float)DomainDouble(Domain, 2, 4.0);
		float Len = (float)DomainDouble(Domain, 3, 0.0);
		if (Thick <= 0.0f) Thick = 4.0f;
		ImVec2 Sz = (Axis == 1) ? ImVec2(Len, Thick) : ImVec2(Thick, Len);
		ImGui::InvisibleButton("##splitter", Sz);
		// 拖拽态回传给调用方，由它调整实际宽度
		bool Dragging = ImGui::IsItemActive();
		if (Dragging) {
			ImVec2 D = ImGui::GetIO().MouseDelta;
			PutUInt((unsigned int)((Axis == 0 ? D.x : D.y)), Range);
			return true;
		}
		PutUInt(0, Range);
		// 画出可见细线，否则用户看不见分割条在哪
		ImVec2 Min = ImGui::GetItemRectMin();
		ImVec2 Max = ImGui::GetItemRectMax();
		ImGui::GetWindowDrawList()->AddRectFilled(Min, Max,
			ImGui::GetColorU32(ImGuiCol_Separator));
		return true;
	}

	// ScrollRegion：Domain = {handle, 宽, 高, flags}
	//   flags bit0=横向滚动 bit1=边框
	bool ImGuiBeginChildFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		float W = (float)DomainDouble(Domain, 1, 0.0);
		float H = (float)DomainDouble(Domain, 2, 0.0);
		unsigned int Flags = DomainUInt(Domain, 3, 0);
		// 可选 [4]：子区 ID。**必须唯一**——
		// 早先写死 "##scroll"，同一个窗口里两个子区会被 ImGui 认成
		// 同一个子窗口（ID 冲突），表现是第二个子区的内容画到第一个里去。
		// 复刻侧栏+主区这种并排布局时立刻暴露。
		std::string Id = DomainString(Domain, 4);
		if (Id.empty()) Id = "##scroll";
		// ImGui 1.93 起 BeginChild 的第三参变成 ImGuiChildFlags，
		// 而 AlwaysUseWindowPadding 也迁到了 ImGuiChildFlags —— 用旧名会报未声明。
		ImGuiWindowFlags F = 0;
		if (Flags & 1) F |= ImGuiWindowFlags_HorizontalScrollbar;
		ImGuiChildFlags CF = 0;
		if (Flags & 2) CF |= ImGuiChildFlags_Borders;
		bool Ok = ImGui::BeginChild(Id.c_str(), ImVec2(W, H), CF, F);
		PutBool(Ok, Range);
		return true;
	}

	bool ImGuiEndChildFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::EndChild();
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

	// 上一个控件的屏幕矩形：Domain = {句柄}；Range = Order[4]{x0,y0,x1,y1}（Double）。
	// 为什么需要它：注入点击要求坐标与控件实际布局一致，而布局取决于
	// 字体、边距、DPI——写死坐标的验收会随环境漂移。
	// 有它才能「先取矩形、再点其中心」，也才能把可控的点击写进自动化测试。
	bool ImGuiItemRectFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImVec2 A = ImGui::GetItemRectMin();
		ImVec2 B = ImGui::GetItemRectMax();
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		double Vals[4] = { (double)A.x, (double)A.y, (double)B.x, (double)B.y };
		for (unsigned int I = 0; I < 4; I++) {
			Element V;
			NewUIntElementFunction(EmptyElement, V);
			GetUIntElement(V) = (unsigned int)sizeof(double);
			ResizeElementFunction(V, GetEleOrder(Range, I));
			ReleaseElementFunction(EmptyElement, V);
			memcpy_s(GetEleOrder(Range, I).KeySpace, sizeof(double), &Vals[I], sizeof(double));
		}
		return true;
	}

	// ===== 复刻前端视觉所需的表现力原语 =====
	// 前端的排版能力（大标题、自动换行、可选中项、固定间隔）ImGui
	// 都不会自动给，必须逐个暴露。缺一个就只能「所有字一样大」，
	// 界面的信息层次就没了——那正是浏览器界面与调试面板的区别。

	// ImGuiInputMultiline：Domain = {句柄, 标签, 初始内容, 容量 UInt, 宽 UInt, 高 UInt}
	// Range = 当前全文（每次调用都回传，不做 EnterReturnsTrue——
	// 多行编辑里回车是换行，不是提交）。
	// 工作区脚本编辑器需要它：单行 InputText 放不下 .lan 脚本。
	bool ImGuiInputMultilineFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { MakeStream("", Range); return false; }
		std::string Label = DomainString(Domain, 1);
		std::string Init = DomainString(Domain, 2);
		unsigned int Cap = DomainUInt(Domain, 3, 8192);
		if (Cap < 64) Cap = 64;
		if (Cap > 1u << 20) Cap = 1u << 20;	// 1MB 上限，防误传天文数字
		float W = (float)DomainUInt(Domain, 4, 0);
		float H = (float)DomainUInt(Domain, 5, 0);
		if (W <= 0.0f) W = 800.0f;
		if (H <= 0.0f) H = 360.0f;

		std::vector<char> Buf(Cap + 1, 0);
		size_t Copy = Init.size() < Cap ? Init.size() : Cap;
		if (Copy) memcpy_s(Buf.data(), Cap, Init.data(), Copy);
		// 不设 ImGuiInputTextFlags_CallbackResize：缓冲是定长的，
		// 超长会被截断而不是崩溃（截断可见，崩溃不可见）。
		ImGui::InputTextMultiline(Label.c_str(), Buf.data(), Cap + 1,
			ImVec2(W, H), ImGuiInputTextFlags_AllowTabInput);
		MakeStream(Buf.data(), Range);
		return true;
	}

	// ImGuiTextColored：Domain = {句柄, 文本, ARGB UInt}；Range = Bool
	// 为什么单独做原语而不是暴露 PushStyleColor/PopStyleColor：
	// 那两个必须严格配对，脚本少写一条 Pop 就会把后续所有文字染成同色，
	// 而且很难看出是哪一处漏了。合成一条原语，配对在库内保证。
	bool ImGuiTextColoredFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Text = DomainString(Domain, 1);
		unsigned int Argb = DomainUInt(Domain, 2, 0);
		ImVec4 C(
			((Argb >> 16) & 0xFF) / 255.0f,
			((Argb >> 8) & 0xFF) / 255.0f,
			(Argb & 0xFF) / 255.0f,
			((Argb >> 24) & 0xFF) / 255.0f);
		ImGui::PushStyleColor(ImGuiCol_Text, C);
		ImGui::TextUnformatted(Text.c_str());
		ImGui::PopStyleColor();
		PutBool(true, Range);
		return true;
	}

	// ImGuiTextSized：Domain = {句柄, 文本, 字号 Double}；Range = Bool
	// 用于 Hero 大标题（前端 clamp(34px,5.4vw,62px)）与统计数字。
	// 1.93 的 PushFont 需要 (ImFont*, size) 两个参数才能缩放。
	bool ImGuiTextSizedFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Text = DomainString(Domain, 1);
		float Size = (float)DomainDouble(Domain, 2, 0.0);
		ImFont* F = ImGui::GetIO().FontDefault;
		if (F == nullptr || Size <= 0.0f) {
			ImGui::TextUnformatted(Text.c_str());
		}
		else {
			ImGui::PushFont(F, Size);
			ImGui::TextUnformatted(Text.c_str());
			ImGui::PopFont();
		}
		PutBool(true, Range);
		return true;
	}

	// ImGuiTextWrapped：Domain = {句柄, 文本}；Range = Bool
	// 前端 hero-sub / sidebar-note 都是长句，不换行会横向溢出。
	bool ImGuiTextWrappedFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextUnformatted(DomainString(Domain, 1).c_str());
		ImGui::PopTextWrapPos();
		PutBool(true, Range);
		return true;
	}

	// ImGuiSelectable：Domain = {句柄, 标签, 是否选中 UInt}；Range = 是否被点
	// 导航项要用它：Selectable 自带「选中底色」，是 ImGui 里唯一
	// 能表达「当前在哪一页」的内建控件（Button 点了没有持续态）。
	bool ImGuiSelectableFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		std::string Label = DomainString(Domain, 1);
		bool Selected = DomainUInt(Domain, 2, 0) != 0;
		bool Clicked = ImGui::Selectable(Label.c_str(), Selected);
		PutBool(Clicked, Range);
		return true;
	}

	// ImGuiDummy：Domain = {句柄, 宽 Double, 高 Double}；Range = Bool
	// 前端靠 margin/padding 造节奏；ImGui 没有 margin，只能显式占位。
	bool ImGuiDummyFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		float W = (float)DomainDouble(Domain, 1, 0.0);
		float H = (float)DomainDouble(Domain, 2, 0.0);
		ImGui::Dummy(ImVec2(W, H));
		PutBool(true, Range);
		return true;
	}

	// ImGuiSeparatorText：Domain = {句柄, 文本}；Range = Bool
	// 面板标题（前端的 "// 内核状态"）用它比手画分隔线更贴近原生观感。
	bool ImGuiSeparatorTextFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SeparatorText(DomainString(Domain, 1).c_str());
		PutBool(true, Range);
		return true;
	}

	// ===== 主题应用：把色槽/样式变量写进 ImGui 上下文 =====
	// 为什么放在 ImGuiCore 而不是 ImGuiTheme：主题库在设计上
	// **零 imgui 依赖**（它只编码数据，不碰上下文）。而「谁去写
	// ImGui::GetStyle()」必须有人做——就是这里。
	//
	// 这个是复刻前端视觉的基础：没有它，界面只能长成 ImGui 默认灰，
	// 前端的琥珀磷光配色一点也用不上。
	//
	// ImGuiSetStyleColor：Domain = {句柄, 色槽码 UInt, ARGB UInt}；Range = Bool
	bool ImGuiSetStyleColorFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		unsigned int Slot = DomainUInt(Domain, 1, UINT_MAX);
		unsigned int Argb = DomainUInt(Domain, 2, 0);
		// 槽码越界必须明确失败：静默忽略会让「配色没生效」变成
		// 「写错了槽码但看不出来」——颜色类 bug 最难查。
		if (Slot >= (unsigned int)ImGuiCol_COUNT) {
			SetError(6, "style color slot out of range");
			PutBool(false, Range);
			return true;
		}
		ImVec4 C(
			((Argb >> 16) & 0xFF) / 255.0f,
			((Argb >> 8) & 0xFF) / 255.0f,
			(Argb & 0xFF) / 255.0f,
			((Argb >> 24) & 0xFF) / 255.0f);
		ImGui::GetStyle().Colors[Slot] = C;
		PutBool(true, Range);
		return true;
	}

	// ImGuiSetStyleVar：Domain = {句柄, 变量码 UInt, 值 Double}；Range = Bool
	// 变量码见下面的 StyleVar 编号表（本库自定义，刻意不用 ImGuiStyleVar_ 原值：
	// 那个枚举会随 ImGui 版本变动，用自定义编号才能保证「库版本换了、脚本不炸」）。
	bool ImGuiSetStyleVarFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		unsigned int Code = DomainUInt(Domain, 1, UINT_MAX);
		double V = DomainDouble(Domain, 2, 0.0);
		ImGuiStyle& St = ImGui::GetStyle();
		float F = (float)V;
		switch (Code) {
		case 0: St.Alpha = F; break;
		case 1: St.FramePadding.x = F; break;
		case 2: St.FramePadding.y = F; break;
		case 3: St.WindowRounding = F; break;
		case 4: St.FrameRounding = F; break;
		case 5: St.ItemSpacing.x = F; break;
		case 6: St.ItemSpacing.y = F; break;
		case 7: St.WindowPadding.x = F; break;
		case 8: St.WindowPadding.y = F; break;
		case 9: St.WindowBorderSize = F; break;
		case 10: St.FrameBorderSize = F; break;
		case 11: St.ChildBorderSize = F; break;
		case 12: St.PopupRounding = F; break;
		case 13: St.TabRounding = F; break;
		case 14: St.ScrollbarRounding = F; break;
		case 15: St.ScrollbarSize = F; break;
		case 16: St.GrabMinSize = F; break;
		case 17: St.CellPadding.x = F; break;
		case 18: St.CellPadding.y = F; break;
		case 19: St.SeparatorTextBorderSize = F; break;
		case 20: St.DisabledAlpha = F; break;
		default:
			SetError(6, "style var code out of range");
			PutBool(false, Range);
			return true;
		}
		PutBool(true, Range);
		return true;
	}

	// ===== 画布绘图（图谱用）=====
	// 为什么必须补这一组：图谱是「节点 + 连线」，用文本/表格画不出来。
	// 坐标一律用**画布局部坐标**（相对 DrawLayer 记下的原点），
	// 调用方不必关心窗口位置与滚动——那是屏幕坐标，完全不可控。

	// ImGuiDrawLayer：Domain = {句柄, 宽 Double, 高 Double}；Range = Bool
	// 占位并记下原点；之后的绘制都相对它。
	bool ImGuiDrawLayerFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		float W = (float)DomainDouble(Domain, 1, 400.0);
		float H = (float)DomainDouble(Domain, 2, 300.0);
		if (W <= 0.0f) W = 400.0f;
		if (H <= 0.0f) H = 300.0f;
		ImVec2 Origin = ImGui::GetCursorScreenPos();
		E->CanvasOx = Origin.x;
		E->CanvasOy = Origin.y;
		// **必须设裁剪矩形**。不设时所有画布图元（圆点/连线/文字）都会画到
		// 窗口的任意位置——超出画布的部分直接落在左侧导航栏和下方区域，
		// 看起来像「画布外的东西也在渲染」。
		// 宿主侧虽然会按坐标裁剪，但那只覆盖「整个节点都在外面」的情况；
		// 半个圆、一段穿过边界的连线仍会溢出。裁剪矩形是最后一道保证。
		ImGui::PushClipRect(Origin, ImVec2(Origin.x + W, Origin.y + H), true);
		// 背景板：没有它，深色背景上的连线几乎看不见
		ImGui::GetWindowDrawList()->AddRectFilled(
			Origin, ImVec2(Origin.x + W, Origin.y + H), IM_COL32(11, 14, 17, 255));
		// 网格线：对齐前端 body 的 44px 网格氛围
		for (float X = 0.0f; X < W; X += 44.0f) {
			ImGui::GetWindowDrawList()->AddLine(
				ImVec2(Origin.x + X, Origin.y),
				ImVec2(Origin.x + X, Origin.y + H),
				IM_COL32(242, 169, 59, 9));
		}
		for (float Y = 0.0f; Y < H; Y += 44.0f) {
			ImGui::GetWindowDrawList()->AddLine(
				ImVec2(Origin.x, Origin.y + Y),
				ImVec2(Origin.x + W, Origin.y + Y),
				IM_COL32(242, 169, 59, 9));
		}
		// 用 InvisibleButton 占位并捕获输入：Dummy 无法接收鼠标，
		// 而画布交互（拖拽平移/滚轮缩放/点选节点）必须有 item 才能做命中。
		ImGui::InvisibleButton("##canvas", ImVec2(W, H));
		E->CanvasW = W;
		E->CanvasH = H;
		// 输入采集必须在**这里**：InvisibleButton 刚求值完，item 就是画布本身，
		// 此刻的 IsItemHovered / MouseDelta / MouseWheel 才是这套数值的
		// 同一次求值结果。放到建树阶段（CanvasInput）读，拿的是上一帧
		// 最后一个控件的状态，而且那时根本不在帧内。
		{
			ImGuiIO& IO = ImGui::GetIO();
			E->InHovered = ImGui::IsItemHovered();
			// 用 IsMouseClicked 而不是 IsItemClicked：后者要求「上一帧已 hover」
			// 且「本帧按下」，跨帧条件太严——测试注入很难同时满足，
			// 真实使用时快速点击也可能漏判。这里判「本帧按下 + item hovered」
			// 语义相同但只看当帧。
			//
			// 点击判定必须**推迟到松开**：拖拽也从按下开始，按下帧同样
			// 满足「hovered + 按下」。所以在按下时记起点，松开时比总位移，
			// 位移小于 5px 才算点击（与前端 `moved` 标记同语义）。
			bool WasDown = E->InDown;
			E->InDown = IO.MouseDown[0];
			E->InClicked = false;
			if (E->InHovered && !WasDown && E->InDown) {
				E->GestActive = true;
				E->GestX = IO.MousePos.x;
				E->GestY = IO.MousePos.y;
			}
			if (E->GestActive && WasDown && !E->InDown) {
				double Gx = IO.MousePos.x - E->GestX;
				double Gy = IO.MousePos.y - E->GestY;
				if (Gx * Gx + Gy * Gy <= 25.0) E->InClicked = true;
				E->GestActive = false;
			}
			if (!E->InDown && !E->InHovered) E->GestActive = false;
			E->InMx = (double)(IO.MousePos.x - Origin.x);
			E->InMy = (double)(IO.MousePos.y - Origin.y);
			E->InDragX = E->InHovered ? (double)IO.MouseDelta.x : 0.0;
			E->InDragY = E->InHovered ? (double)IO.MouseDelta.y : 0.0;
			E->InWheel = E->InHovered ? (double)IO.MouseWheel : 0.0;
			E->InValid = true;
		}
		ImGui::PopClipRect();
		PutBool(true, Range);
		return true;
	}

	// ImGuiCanvasInput：Domain = {句柄}；
	// Range = Order[7]{hovered:Bool, mx:Double, my:Double（画布局部坐标）,
	//                   dragX:Double, dragY:Double（本帧拖动增量）,
	//                   wheel:Double（滚轮增量）, clicked:UInt（本帧是否点击）}
	// 为什么合成一条：交互判定的几个量（hovered/drag/wheel/clicked）
	// 必须取自**同一帧的同一次 item 求值**；拆成多条原语会各自重新求值，
	// 得到互相矛盾的组合（实测：hovered=true 而 drag=0）。
	bool ImGuiCanvasInputFunction(Element& Domain, Element& Range)
	{
		// 只读缓存，**不要求帧内**：建树阶段（BuildPage）本来就在帧外，
		// 用 RequireFrame 会直接失败——这正是交互从未生效的根因。
		// 缓存由 DrawLayer 在渲染阶段（InvisibleButton 求值之后）写入。
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		bool Hovered = E->InHovered;
		bool Clicked = E->InClicked;
		double MX = E->InMx;
		double MY = E->InMy;
		// 只有按住拖动才算平移；单击（未按）不给位移，
		// 否则点一下节点整张图会跟着挪。
		double DX = E->InDown ? E->InDragX : 0.0;
		double DY = E->InDown ? E->InDragY : 0.0;
		double Wh = E->InWheel;

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 7;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		{
			Element B;
			NewBoolElementFunction(EmptyElement, B);
			GetBoolElement(B) = Hovered;
			GetEleOrder(Range, 0) &= B;
		}
		double Vals[5] = { MX, MY, DX, DY, Wh };
		for (int I = 0; I < 5; I++) {
			Element V;
			NewUIntElementFunction(EmptyElement, V);
			GetUIntElement(V) = (unsigned int)sizeof(double);
			ResizeElementFunction(V, GetEleOrder(Range, I + 1));
			ReleaseElementFunction(EmptyElement, V);
			memcpy_s(GetEleOrder(Range, I + 1).KeySpace, sizeof(double),
				&Vals[I], sizeof(double));
		}
		{
			Element C;
			NewUIntElementFunction(EmptyElement, C);
			GetUIntElement(C) = Clicked ? 1u : 0u;
			GetEleOrder(Range, 6) &= C;
		}
		return true;
	}

	// 画布裁剪区（RAII）。
	// 为什么每个绘制原语都要自己设：DrawLayer 里 Push 的裁剪矩形在它返回前
	// 就 Pop 了，而 DrawLine/DrawCircle/DrawText 是**之后各自独立调用**的，
	// 那时裁剪区已恢复为窗口区域——越界的圆点会画到左侧导航栏上，
	// 穿过边界的连线会伸到画布外，这正是「画布外还在渲染」的直接原因。
	// 宿主侧的坐标裁剪只能挡掉「整个节点都在外面」，半个圆和跨界线段挡不住，
	// 所以这里必须有硬裁剪兜底。
	struct CanvasClip {
		bool Active = false;
		CanvasClip(ContextEntry* E)
		{
			if (E == nullptr || E->CanvasW <= 0.0f || E->CanvasH <= 0.0f) return;
			ImGui::PushClipRect(ImVec2(E->CanvasOx, E->CanvasOy),
				ImVec2(E->CanvasOx + E->CanvasW, E->CanvasOy + E->CanvasH), true);
			Active = true;
		}
		~CanvasClip() { if (Active) ImGui::PopClipRect(); }
	};

	// ImGuiDrawLine：Domain = {句柄, x1,y1,x2,y2 Double, ARGB UInt, 粗细 Double}
	bool ImGuiDrawLineFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		CanvasClip Clip(E);	// 越界即被裁掉，不画到画布外
		float X1 = (float)DomainDouble(Domain, 1, 0.0);
		float Y1 = (float)DomainDouble(Domain, 2, 0.0);
		float X2 = (float)DomainDouble(Domain, 3, 0.0);
		float Y2 = (float)DomainDouble(Domain, 4, 0.0);
		unsigned int Argb = DomainUInt(Domain, 5, 0xFF3A4552);
		float Thick = (float)DomainDouble(Domain, 6, 1.0);
		if (Thick <= 0.0f) Thick = 1.0f;
		ImU32 C = IM_COL32((Argb >> 16) & 0xFF, (Argb >> 8) & 0xFF,
			Argb & 0xFF, (Argb >> 24) & 0xFF);
		ImGui::GetWindowDrawList()->AddLine(
			ImVec2(E->CanvasOx + X1, E->CanvasOy + Y1),
			ImVec2(E->CanvasOx + X2, E->CanvasOy + Y2), C, Thick);
		PutBool(true, Range);
		return true;
	}

	// ImGuiDrawCircle：Domain = {句柄, cx,cy Double, 半径 Double, ARGB UInt, 填充 UInt}
	bool ImGuiDrawCircleFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		CanvasClip Clip(E);
		float Cx = (float)DomainDouble(Domain, 1, 0.0);
		float Cy = (float)DomainDouble(Domain, 2, 0.0);
		float R = (float)DomainDouble(Domain, 3, 6.0);
		unsigned int Argb = DomainUInt(Domain, 4, 0xFFF2A93B);
		unsigned int Fill = DomainUInt(Domain, 5, 1);
		if (R <= 0.0f) R = 6.0f;
		ImU32 C = IM_COL32((Argb >> 16) & 0xFF, (Argb >> 8) & 0xFF,
			Argb & 0xFF, (Argb >> 24) & 0xFF);
		ImVec2 Center(E->CanvasOx + Cx, E->CanvasOy + Cy);
		if (Fill) ImGui::GetWindowDrawList()->AddCircleFilled(Center, R, C, 24);
		else ImGui::GetWindowDrawList()->AddCircle(Center, R, C, 24, 1.5f);
		PutBool(true, Range);
		return true;
	}

	// ImGuiDrawTriangle：Domain = {句柄, x1,y1,x2,y2,x3,y3 Double, ARGB UInt}；Range = Bool
	// 用途：图谱边方向箭头。原本只有 DrawLine/DrawCircle，画不出箭头尖端，
	// 导致「有向引用」在界面上退化成无向连线——方向信息完全丢失。
	bool ImGuiDrawTriangleFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		CanvasClip Clip(E);
		float X1 = (float)DomainDouble(Domain, 1, 0.0);
		float Y1 = (float)DomainDouble(Domain, 2, 0.0);
		float X2 = (float)DomainDouble(Domain, 3, 0.0);
		float Y2 = (float)DomainDouble(Domain, 4, 0.0);
		float X3 = (float)DomainDouble(Domain, 5, 0.0);
		float Y3 = (float)DomainDouble(Domain, 6, 0.0);
		unsigned int Argb = DomainUInt(Domain, 7, 0xFFF2A93B);
		ImU32 C = IM_COL32((Argb >> 16) & 0xFF, (Argb >> 8) & 0xFF,
			Argb & 0xFF, (Argb >> 24) & 0xFF);
		ImGui::GetWindowDrawList()->AddTriangleFilled(
			ImVec2(E->CanvasOx + X1, E->CanvasOy + Y1),
			ImVec2(E->CanvasOx + X2, E->CanvasOy + Y2),
			ImVec2(E->CanvasOx + X3, E->CanvasOy + Y3), C);
		PutBool(true, Range);
		return true;
	}

	// ImGuiDrawText：Domain = {句柄, x,y Double, 文本, ARGB UInt}；Range = Bool
	bool ImGuiDrawTextFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		CanvasClip Clip(E);
		float X = (float)DomainDouble(Domain, 1, 0.0);
		float Y = (float)DomainDouble(Domain, 2, 0.0);
		std::string Text = DomainString(Domain, 3);
		unsigned int Argb = DomainUInt(Domain, 4, 0xFFE8E4DB);
		ImU32 C = IM_COL32((Argb >> 16) & 0xFF, (Argb >> 8) & 0xFF,
			Argb & 0xFF, (Argb >> 24) & 0xFF);
		// **走 ImGui 的正常文字路径，不用 DrawList::AddText**。
		// AddText 直接往绘制列表写字形索引，不经过排版路径，因此不申请字形；
		// 而 1.93 是「按需动态加载字形」，中文没有内嵌字形 → 画出来一片空白。
		// 改用 SetCursorScreenPos + TextUnformatted：这条路必经 FindGlyph。
		// 用完立刻把光标还原，不破坏后续布局。
		ImVec2 Save = ImGui::GetCursorScreenPos();
		ImGui::SetCursorScreenPos(ImVec2(E->CanvasOx + X, E->CanvasOy + Y));
		ImGui::PushStyleColor(ImGuiCol_Text, C);
		ImGui::TextUnformatted(Text.c_str());
		ImGui::PopStyleColor();
		ImGui::SetCursorScreenPos(Save);
		PutBool(true, Range);
		return true;
	}

	// ===== 期九新增：输入注入（控件交互闭环）=====
	// headless 路径没有真实输入事件源，控件（Button/Checkbox/Slider/InputText）
	// 的 Range 永远只反映初值 —— 谓「调用了、参数对了，但行为无法验证」。
	// 这两个原语直接把事件写入 ImGuiIO 的事件队列，使 Range 能真正变化。

	// ImGuiInjectMouse：Domain = {句柄, X Double, Y Double, Down UInt}；Range = Bool。
	// 坐标必须与其后控件的实际布局位置一致（imgui 按屏幕坐标做命中测试）。
	// Down != 0 表示按下态；注入「按下」需要两次调用（先 1 后 0）才能形成一次点击。
	bool ImGuiInjectMouseFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGuiIO& IO = ImGui::GetIO();
		// 允许有符号：负坐标是合法的「移出窗口」位置
		double DX = DomainDouble(Domain, 1, -1e9);
		double DY = DomainDouble(Domain, 2, -1e9);
		unsigned int Down = DomainUInt(Domain, 3, 0);
		if (DX > -1e8) IO.AddMousePosEvent((float)DX, (float)DY);
		IO.AddMouseButtonEvent(0, Down != 0);
		PutBool(true, Range);
		return true;
	}

	// ImGuiInjectWheel：Domain = {句柄, 滚轮增量 Double}；Range = Bool。
	// 允许在非帧态调用（NewFrame 之前排队）。画布缩放无法自动化验证
	// 就是因为没有这个入口——鼠标位置可以注入，滚轮不行。
	bool ImGuiInjectWheelFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		double W = DomainDouble(Domain, 1, 0.0);
		ImGui::GetIO().AddMouseWheelEvent(0.0f, (float)W);
		PutBool(true, Range);
		return true;
	}

	// ImGuiInjectChar：Domain = {句柄, 字符码 UInt}；Range = Bool。
	// 走 AddInputCharacter，用于向当前聚焦的 InputText 送字符。
	bool ImGuiInjectCharFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireFrame(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		unsigned int Ch = DomainUInt(Domain, 1, 0);
		if (Ch != 0) {
			ImGuiIO& IO = ImGui::GetIO();
			IO.AddInputCharacter((unsigned int)Ch);
		}
		PutBool(true, Range);
		return true;
	}

	// ImGuiInjectClick：Domain = {句柄, X Double, Y Double}；Range = Bool。
	// 允许在 **非帧态** 调用（NewFrame 之前），把光标位置与按下态排进事件队列；
	// NewFrame 消费后，本帧的 Button/Slider 即命中并返回真。
	// 这是交互闭环的关键：点击判定跨帧，必须在帧开始前就把按下态准备好。
	bool ImGuiInjectClickFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		ImGuiIO& IO = ImGui::GetIO();
		double DX = DomainDouble(Domain, 1, 0.0);
		double DY = DomainDouble(Domain, 2, 0.0);
		// 关闭事件 trickle：默认 ConfigInputTrickleEventQueue=true 会把
		// 「移动」与「按下」拆到不同帧分派，导致单帧内永远「位置对但没按下」。
		IO.ConfigInputTrickleEventQueue = false;
		IO.AddMousePosEvent((float)DX, (float)DY);
		IO.AddMouseButtonEvent(0, true);
		PutBool(true, Range);
		return true;
	}

	// ImGuiInjectRelease：Domain = {句柄, X Double, Y Double}；Range = Bool。
	// 排入「松开」事件。imgui 的点击 = 上一帧按下 + 本帧松开，
	// 故一次完整点击需要先 InjectClick（按下）再 InjectRelease（松开），
	// 且两者分处不同帧（中间要经过一次 NewFrame + Button 调用）。
	bool ImGuiInjectReleaseFunction(Element& Domain, Element& Range)
	{
		ContextEntry* E = RequireOwned(DomainHandle(Domain));
		if (E == nullptr) { PutBool(false, Range); return false; }
		ImGui::SetCurrentContext(E->Ctx);
		ImGuiIO& IO = ImGui::GetIO();
		double DX = DomainDouble(Domain, 1, -1e9);
		double DY = DomainDouble(Domain, 2, -1e9);
		IO.ConfigInputTrickleEventQueue = false;
		if (DX > -1e8) IO.AddMousePosEvent((float)DX, (float)DY);
		IO.AddMouseButtonEvent(0, false);
		PutBool(true, Range);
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
	__declspec(dllexport) Q_A::Map ImGuiTable(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTableFunction);
	__declspec(dllexport) Q_A::Map ImGuiEndTable(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiEndTableFunction);
	__declspec(dllexport) Q_A::Map ImGuiTableNextRow(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTableNextRowFunction);
	__declspec(dllexport) Q_A::Map ImGuiTableNextCol(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTableNextColFunction);
	__declspec(dllexport) Q_A::Map ImGuiBeginTabBar(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiBeginTabBarFunction);
	__declspec(dllexport) Q_A::Map ImGuiEndTabBar(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiEndTabBarFunction);
	__declspec(dllexport) Q_A::Map ImGuiBeginTabItem(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiBeginTabItemFunction);
	__declspec(dllexport) Q_A::Map ImGuiEndTabItem(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiEndTabItemFunction);
	__declspec(dllexport) Q_A::Map ImGuiSplitter(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ImGuiSplitterFunction);
	__declspec(dllexport) Q_A::Map ImGuiBeginChild(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiBeginChildFunction);
	__declspec(dllexport) Q_A::Map ImGuiEndChild(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiEndChildFunction);
	__declspec(dllexport) Q_A::Map ImGuiTree(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTreeFunction);
	__declspec(dllexport) Q_A::Map ImGuiTreePop(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiTreePopFunction);
	__declspec(dllexport) Q_A::Map ImGuiFrameStats(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiFrameStatsFunction);
	// 期九：输入注入（Domain 同为元素序，Range 任意）
	__declspec(dllexport) Q_A::Map ImGuiInjectMouse(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInjectMouseFunction);
	__declspec(dllexport) Q_A::Map ImGuiItemRect(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ImGuiItemRectFunction);
	__declspec(dllexport) Q_A::Map ImGuiDrawLayer(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDrawLayerFunction);
	__declspec(dllexport) Q_A::Map ImGuiCanvasInput(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ImGuiCanvasInputFunction);
	__declspec(dllexport) Q_A::Map ImGuiDrawLine(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDrawLineFunction);
	__declspec(dllexport) Q_A::Map ImGuiDrawCircle(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDrawCircleFunction);
	__declspec(dllexport) Q_A::Map ImGuiDrawTriangle(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDrawTriangleFunction);
	__declspec(dllexport) Q_A::Map ImGuiDrawText(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDrawTextFunction);
	__declspec(dllexport) Q_A::Map ImGuiInputTextMultiline(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ImGuiInputMultilineFunction);
	__declspec(dllexport) Q_A::Map ImGuiTextColored(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTextColoredFunction);
	__declspec(dllexport) Q_A::Map ImGuiTextSized(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTextSizedFunction);
	__declspec(dllexport) Q_A::Map ImGuiTextWrapped(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiTextWrappedFunction);
	__declspec(dllexport) Q_A::Map ImGuiSelectable(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiSelectableFunction);
	__declspec(dllexport) Q_A::Map ImGuiDummy(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiDummyFunction);
	__declspec(dllexport) Q_A::Map ImGuiSeparatorText(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiSeparatorTextFunction);
	__declspec(dllexport) Q_A::Map ImGuiSetStyleColor(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiSetStyleColorFunction);
	__declspec(dllexport) Q_A::Map ImGuiSetStyleVar(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ImGuiSetStyleVarFunction);
	__declspec(dllexport) Q_A::Map ImGuiInjectChar(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInjectCharFunction);
	__declspec(dllexport) Q_A::Map ImGuiInjectClick(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInjectClickFunction);
	__declspec(dllexport) Q_A::Map ImGuiInjectRelease(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInjectReleaseFunction);
	__declspec(dllexport) Q_A::Map ImGuiInjectWheel(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiInjectWheelFunction);
}