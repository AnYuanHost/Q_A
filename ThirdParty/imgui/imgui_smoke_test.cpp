// 期一地基验证：imgui headless 自测（不建窗口、不碰 D3D11）
//
// 目的：证明 vendored 的 imgui 静态库能编译、链接，并在无窗口模式下走通
//       CreateContext -> NewFrame -> 控件 -> Render -> GetDrawData 全链路。
//
// imgui 1.93 实测行为（本测试的断言基准）：
//   - 每个窗口「首帧不出绘制数据」（vtx=0），第 2 帧起才正常输出。
//   - 该行为与窗口名无关，是窗口首次布居 + 字体纹理建立的机制。
//   - 因此凡涉及「应有顶点」的断言，都必须让该窗口跑到第 2 帧。
//
// 退出码 0 = 全部断言通过。

#include "imgui.h"
#include <cstdio>

static int gPass = 0;
static int gFail = 0;

static void Check(const char* Name, bool Cond, const char* Detail = "")
{
	if (Cond) { gPass++; printf("PASS  %s\n", Name); }
	else      { gFail++; printf("FAIL  %s  %s\n", Name, Detail); }
	fflush(stdout);
}

// 建 headless 上下文：设置尺寸/步长 + 声明后端支持纹理
static ImGuiContext* MakeHeadless(float W, float H)
{
	ImGuiContext* Ctx = ImGui::CreateContext();
	ImGui::SetCurrentContext(Ctx);
	ImGuiIO& IO = ImGui::GetIO();
	IO.DisplaySize = ImVec2(W, H);
	IO.DeltaTime = 1.0f / 60.0f;
	IO.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	return Ctx;
}

// 在指定窗口里跑一帧文本，返回该帧顶点数
static int RunTextFrame(const char* Win, const char* Body)
{
	ImGui::NewFrame();
	ImGui::Begin(Win);
	ImGui::Text("%s", Body);
	ImGui::End();
	ImGui::Render();
	return ImGui::GetDrawData()->TotalVtxCount;
}

// ---------------------------------------------------------------- 用例

// 空帧：只 NewFrame/Render，不加任何窗口与控件
static void CaseEmptyFrame()
{
	ImGuiContext* Ctx = MakeHeadless(1280.0f, 720.0f);

	ImGui::NewFrame();
	ImGui::Render();
	ImDrawData* DD = ImGui::GetDrawData();

	Check("空帧 GetDrawData 非空", DD != nullptr);
	Check("空帧 顶点数为 0", DD != nullptr && DD->TotalVtxCount == 0);

	ImGui::DestroyContext(Ctx);
}

// 文本帧：同窗口跑到第 2 帧应出顶点（见文件头说明）
static void CaseTextFrame()
{
	ImGuiContext* Ctx = MakeHeadless(1280.0f, 720.0f);

	int V0 = RunTextFrame("TextWin", "Hello Q_A");   // 首帧，预期 0
	int V1 = RunTextFrame("TextWin", "Hello Q_A");   // 次帧，预期 >0
	ImDrawData* DD = ImGui::GetDrawData();

	Check("文本帧 首帧无绘制数据（1.93 行为）", V0 == 0);
	Check("文本帧 次帧顶点数 > 0", V1 > 0);
	Check("文本帧 次帧 CmdLists 数 > 0", DD != nullptr && DD->CmdLists.Size > 0);
	Check("文本帧 次帧索引数 > 0", DD != nullptr && DD->TotalIdxCount > 0);

	ImGui::DestroyContext(Ctx);
}

// 按钮：未点击返回 false；注入鼠标点击后返回 true
static void CaseButtonClick()
{
	ImGuiContext* Ctx = MakeHeadless(1280.0f, 720.0f);
	ImGuiIO& IO = ImGui::GetIO();

	// 首帧布居，拿到按钮矩形
	bool ClickedFirst = false;
	ImGui::NewFrame();
	ImGui::Begin("BtnWin");
	ClickedFirst = ImGui::Button("Click", ImVec2(80, 24));
	ImVec2 Min = ImGui::GetItemRectMin();
	ImVec2 Max = ImGui::GetItemRectMax();
	ImGui::End();
	ImGui::Render();

	Check("按钮 未点击时返回 false", ClickedFirst == false);

	// imgui 的按钮点击语义：按下与抬起分属两帧，抬起那一帧才返回 true。
	// 注意 AddMouseButtonEvent 是队列化的，必须让事件在目标帧之前入队，
	// 且 NewFrame 内部才会把队列派发到 io 状态上。
	ImVec2 Center((Min.x + Max.x) * 0.5f, (Min.y + Max.y) * 0.5f);

	// 第 2 帧：移动到按钮中心
	IO.AddMousePosEvent(Center.x, Center.y);
	ImGui::NewFrame();
	ImGui::Begin("BtnWin");
	ImGui::Button("Click", ImVec2(80, 24));
	ImGui::End();
	ImGui::Render();

	// 第 3 帧：按下
	IO.AddMouseButtonEvent(0, true);
	ImGui::NewFrame();
	ImGui::Begin("BtnWin");
	bool ClickedDown = ImGui::Button("Click", ImVec2(80, 24));
	ImGui::End();
	ImGui::Render();

	// 第 4 帧：抬起 -> 本帧报告点击
	IO.AddMouseButtonEvent(0, false);
	ImGui::NewFrame();
	ImGui::Begin("BtnWin");
	bool ClickedUp = ImGui::Button("Click", ImVec2(80, 24));
	ImGui::End();
	ImGui::Render();

	Check("按钮 按下帧不报告点击", ClickedDown == false);
	Check("按钮 抬起帧报告点击", ClickedUp == true);

	ImGui::DestroyContext(Ctx);
}

// 复选框：返回变化后的值
static void CaseCheckbox()
{
	ImGuiContext* Ctx = MakeHeadless(1280.0f, 720.0f);

	bool State = true;
	ImGui::NewFrame();
	ImGui::Begin("CbWin");
	ImGui::Checkbox("Enable", &State);
	ImGui::End();
	ImGui::Render();

	Check("复选框 无输入时值不变", State == true);

	ImGui::DestroyContext(Ctx);
}

// 多帧稳定性：连续 10 帧不崩，且稳定态持续出图
static void CaseMultiFrame()
{
	ImGuiContext* Ctx = MakeHeadless(1280.0f, 720.0f);

	int VtxStable = 0;
	for (int i = 0; i < 10; i++)
	{
		ImGui::NewFrame();
		ImGui::Begin("MultiWin");
		ImGui::Text("Frame %d", i);
		ImGui::End();
		ImGui::Render();
		if (i >= 2) VtxStable += ImGui::GetDrawData()->TotalVtxCount;
	}
	Check("连续 10 帧 稳定态持续出图", VtxStable > 0);

	ImGui::DestroyContext(Ctx);
}

// 多实例：两个 Context 互不干扰
static void CaseMultiContext()
{
	ImGuiContext* A = MakeHeadless(640.0f, 480.0f);
	ImGuiContext* B = MakeHeadless(800.0f, 600.0f);
	Check("两个 Context 地址不同", A != B);

	// 各自在自己的窗口里跑到第 2 帧（1.93 GetIO() 不接受 context 参数）
	ImGui::SetCurrentContext(A);
	RunTextFrame("WinA", "ContextA");
	int VA = RunTextFrame("WinA", "ContextA");

	ImGui::SetCurrentContext(B);
	RunTextFrame("WinB", "ContextB");
	int VB = RunTextFrame("WinB", "ContextB");

	Check("ContextA 独立出图", VA > 0);
	Check("ContextB 独立出图", VB > 0);

	ImGui::DestroyContext(A);
	ImGui::DestroyContext(B);
}

// 实例反复创建销毁：无崩溃且每次都出图
static void CaseRepeatInitDestroy()
{
	bool AllOk = true;
	for (int i = 0; i < 10; i++)
	{
		ImGuiContext* Ctx = MakeHeadless(640.0f, 480.0f);
		RunTextFrame("RW", "round");
		int V = RunTextFrame("RW", "round");
		if (V <= 0) AllOk = false;
		ImGui::DestroyContext(Ctx);
	}
	Check("10 次 Init/Destroy 往返全部出图", AllOk);
}

int main()
{
	printf("imgui 版本: %s (num=%d)\n", ImGui::GetVersion(), IMGUI_VERSION_NUM);
	printf("---- headless 自测开始 ----\n");
	fflush(stdout);

	printf("[run] CaseEmptyFrame\n"); fflush(stdout);
	CaseEmptyFrame();
	printf("[run] CaseTextFrame\n"); fflush(stdout);
	CaseTextFrame();
	printf("[run] CaseButtonClick\n"); fflush(stdout);
	CaseButtonClick();
	printf("[run] CaseCheckbox\n"); fflush(stdout);
	CaseCheckbox();
	printf("[run] CaseMultiFrame\n"); fflush(stdout);
	CaseMultiFrame();
	printf("[run] CaseMultiContext\n"); fflush(stdout);
	CaseMultiContext();
	printf("[run] CaseRepeatInitDestroy\n"); fflush(stdout);
	CaseRepeatInitDestroy();

	printf("---- 结果: %d PASS / %d FAIL ----\n", gPass, gFail);
	fflush(stdout);
	return gFail == 0 ? 0 : 1;
}
