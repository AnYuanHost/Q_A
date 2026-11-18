// QaGuiApp —— 界面状态与建树（把「状态」和「怎么画」分开）
//
// 为什么要分：按钮点击只能在 Render 之后取到命令（ImGui 不允许帧中改
// 窗口栈），而改了状态又必须重建成树才能影响下一帧。如果树里直接存
// 「这次请求的结果」，命令与树就会互相纠缠——每次点击都要就地改树，
// 而树是 Element 树（移动语义），改它的顺序错一步就整棵悬垂。
//
// 所以：State 是纯数据（要查哪些 op、开了哪几个库的对象页），
// BuildTree(State) 每次都从头建一棵新树。命令只改 State，
// 下一帧重建。这和「帧内取命令」相比少一次特判，也天然支持任意次点击。
#pragma once

#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>

#include "QaGuiSvc.h"

namespace QaGuiApp {

	// 一条要显示的数据页请求
	struct PageReq {
		std::string Op;
		std::vector<QaGuiSvc::Node> Params;
		std::string LinkSpec;	// 可点击列声明（列名:命令前缀），空=只读
		std::string Title;
		std::string Id;
		bool IsKbObjects = false;
	};

	// ===== 解决方案（按目录扫描，对齐前端 /solutions）=====
	// 为什么不用 ws.sol.list：那个 op 枚举的是**归档对象**，
	// 实测 context=3 返回 277 条、其中混入大量非方案对象；
	// 而真正的方案脚本是 KRS/Data/KRS_Solution 下的 .lan/.pi 文件。
	// 前端也是扫这个目录（28 个文件 / 14 份方案），GUI 必须同源，
	// 否则用户看到的与网页不一致。
	//
	// 归并规则（同前端）：同名 .lan + .pi 视为**一份**方案。
	struct SolutionItem {
		std::string Stem;			// 文件名（不含扩展名）
		std::string LanPath;		// .lan 全路径（空=无）
		std::string PiPath;			// .pi 全路径（空=无）
		unsigned long long Size = 0;	// .lan 大小（无则 .pi）
		unsigned long long Modified = 0;
	};

	inline bool EndsWithNoCase(const std::string& S, const char* Suf)
	{
		size_t N = strlen(Suf);
		if (S.size() < N) return false;
		for (size_t I = 0; I < N; I++) {
			char A = S[S.size() - N + I];
			char B = Suf[I];
			if (A >= 'A' && A <= 'Z') A = (char)(A - 'A' + 'a');
			if (B >= 'A' && B <= 'Z') B = (char)(B - 'A' + 'a');
			if (A != B) return false;
		}
		return true;
	}

	// 递归收集目录下的 .lan/.pi 文件（相对路径 + 文件名）。
	// **必须递归**：KRS/Data/KRS_Solution 下还有 cases/ 子目录，
	// 里面是 4 份 MathCase 方案。原先只扫一层（Dir\*.lan），
	// 实测只数到 90 份，漏掉 cases/ 的 4 份；而前端是递归扫的，得 94 份。
	// 两边不一致，用户会看到「网页比桌面端多 4 份」。
	inline void CollectSolutionFiles(const std::string& Dir,
		const std::string& Rel, std::vector<std::pair<std::string, std::string>>& Out,
		int Depth)
	{
		if (Depth > 6) return;
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA((Dir + "\\*").c_str(), &FD);
		if (H == INVALID_HANDLE_VALUE) return;
		std::vector<std::string> SubDirs;
		do {
			std::string Nm = FD.cFileName;
			if (Nm == "." || Nm == "..") continue;
			if (FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				SubDirs.push_back(Nm);
				continue;
			}
			bool IsLan = EndsWithNoCase(Nm, ".lan");
			bool IsPi = EndsWithNoCase(Nm, ".pi");
			if (!IsLan && !IsPi) continue;
			Out.push_back({ Dir + "\\" + Nm, Rel.empty() ? Nm : (Rel + "/" + Nm) });
		} while (FindNextFileA(H, &FD));
		FindClose(H);
		for (const auto& S : SubDirs) {
			CollectSolutionFiles(Dir + "\\" + S, Rel.empty() ? S : (Rel + "/" + S),
				Out, Depth + 1);
		}
	}

	// 扫描方案目录（递归）。返回按 stem 排序的清单。
	inline std::vector<SolutionItem> ScanSolutions(const std::string& Dir)
	{
		std::vector<SolutionItem> Out;
		std::map<std::string, size_t> Idx;
		std::vector<std::pair<std::string, std::string>> Files;	// {全路径, 相对路径}
		CollectSolutionFiles(Dir, std::string(), Files, 0);
		for (const auto& FP : Files) {
			const std::string& F = FP.second;	// 相对路径（含子目录）
			bool IsLan = EndsWithNoCase(F, ".lan");
			bool IsPi = EndsWithNoCase(F, ".pi");
			if (!IsLan && !IsPi) continue;
			// 必须按最后一个 '.' 截断，不能写死 size-4：
			// ".lan" 是 4 字符而 ".pi" 是 3 字符，写死 -4 会把 .pi 多切一个字符，
			// 于是 "X.lan" → "X" 而 "X.pi" → "X.p"，两者永远配不上对，
			// 90 份方案会被数成 175 份（实测）。
			size_t Slash = F.find_last_of('/');
			std::string Base = (Slash == std::string::npos) ? F : F.substr(Slash + 1);
			std::string SubDir = (Slash == std::string::npos) ? std::string() : F.substr(0, Slash);
			size_t Dot = Base.find_last_of('.');
			std::string Stem = (Dot == std::string::npos) ? Base : Base.substr(0, Dot);
			// 不同子目录下可能有同名方案，用「子目录/stem」做键避免误合并
			std::string Key = SubDir.empty() ? Stem : (SubDir + "/" + Stem);
			auto It = Idx.find(Key);
			size_t Pos;
			if (It == Idx.end()) {
				SolutionItem S;
				S.Stem = Key;
				Out.push_back(S);
				Pos = Out.size() - 1;
				Idx[Key] = Pos;
			}
			else Pos = It->second;
			const std::string& Full = FP.first;
			if (IsLan) Out[Pos].LanPath = Full;
			else Out[Pos].PiPath = Full;
			WIN32_FILE_ATTRIBUTE_DATA FA;
			if (GetFileAttributesExA(Full.c_str(), GetFileExInfoStandard, &FA)) {
				unsigned long long Sz =
					((unsigned long long)FA.nFileSizeHigh << 32) | FA.nFileSizeLow;
				if (IsLan || Out[Pos].Size == 0) Out[Pos].Size = Sz;
				unsigned long long Mt =
					((unsigned long long)FA.ftLastWriteTime.dwHighDateTime << 32) |
					FA.ftLastWriteTime.dwLowDateTime;
				if (Mt > Out[Pos].Modified) Out[Pos].Modified = Mt;
			}
		}
		std::sort(Out.begin(), Out.end(),
			[](const SolutionItem& A, const SolutionItem& B) { return A.Stem < B.Stem; });
		return Out;
	}

	// 读文件全文（读不到返回空）
	inline std::string ReadWholeFile(const std::string& Path)
	{
		std::string Out;
		HANDLE H = CreateFileA(Path.c_str(), GENERIC_READ, FILE_SHARE_READ,
			nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (H == INVALID_HANDLE_VALUE) return Out;
		LARGE_INTEGER Sz;
		if (GetFileSizeEx(H, &Sz) && Sz.QuadPart > 0) {
			Out.resize((size_t)Sz.QuadPart);
			DWORD Got = 0;
			if (!ReadFile(H, &Out[0], (DWORD)Out.size(), &Got, nullptr)) Out.clear();
		}
		CloseHandle(H);
		return Out;
	}

	// 界面状态：全部是纯数据，不含 Element
	struct State {
		std::vector<PageReq> Pages;
		// kbase.list 的名字→context 索引，供 kb.open: 命令回查
		std::vector<std::pair<std::string, unsigned int>> KbIndex;
		// 当前页面（与前端 .nav 的 5 项对应）。
		// 存「页面键」而不是索引：日志与命令里可读，且加减页面不会错位。
		std::string Page = "dashboard";
		// 知识库页当前选中的库（context）
		unsigned int KbCtx = 0;
		// 知识库页选中的对象（si）。0 = 未选中，右侧只显示对象表。
		unsigned int KbObj = 0;
		// 知识库页视图：graph（图谱）/ table（单元表）
		// 知识库页视图：graph（图谱）/ table（单元表）
		std::string KbMode = "table";
		// 解决方案页选中的方案下标（按目录扫描结果排序后的序号）
		size_t SolSel = 0;
		// ImGui 上下文句柄：页面函数要调画布输入原语，但拿不到 main 里的 Ctx，
		// 建上下文后存进来。
		unsigned int ImCtx = 0;
		// ===== 图谱状态（跨帧保持）=====
		// 力导向布局必须跨帧保存位置：界面每帧重建树，位置若存在树里
		// 就会每帧归零、永远收敛不了（表现为节点乱跳或恒在初始环上）。
		std::map<unsigned int, std::pair<double, double>> GraphPos;
		std::vector<std::pair<unsigned int, unsigned int>> GraphEdges;
		unsigned int GraphCtx = 0;		// 位置缓存属于哪个库
		double GraphPanX = 0.0;			// 平移（画布局部坐标）
		double GraphPanY = 0.0;
		double GraphZoom = 1.0;			// 缩放
		unsigned int GraphSelSi = 0;	// 选中节点（0=无）
		int GraphDragNode = -1;			// 正在拖拽的节点下标（-1=无）
		int GraphIters = 0;				// 已迭代轮数（收敛后停止计算）
		// ghost 名字缓存：逐帧重建后不能每帧重查（单次 ~200ms），
		// 查过就记住，失败也记住（GhostTried）避免反复重试。
		std::map<unsigned int, std::string> GhostNames;
		std::set<unsigned int> GhostTried;
		// ===== 图谱数据缓存（性能关键）=====
		// 图谱页要逐帧重建（否则画布输入读不到、字形不加载），但
		// `kbase.objects` 是**一次 daemon 文件交换，实测 172ms**。
		// 若每帧都调，帧率会被钉死在 ~6fps —— 这就是「明显卡顿」的根因。
		// 数据本身只在换库/刷新时才变，所以按 context 缓存解析结果，
		// 逐帧重建只读缓存、不碰 daemon。
		struct GraphNode {
			unsigned int Si = 0;
			std::string Name;
			bool Ghost = false;
		};
		std::vector<GraphNode> GraphNodes;
		std::vector<std::pair<unsigned int, unsigned int>> GraphEdgeList;
		unsigned int GraphDataCtx = 0;		// 缓存对应的 context（0=无缓存）
		bool GraphDataLoaded = false;		// 拉取过（空库也要记住，避免反复重拉）
		unsigned int GraphNamedCtx = 0;		// ghost 补名已处理过的 context
		// 布局映射参数：建树时算好存下，供每帧的输入处理（不重建树）
		// 把鼠标坐标换算到与节点同域。存的是「上一次建树时的映射」——
		// 布局本身不随鼠标变化，所以这份参数始终有效。
		double GraphLayoutScale = 1.0;
		double GraphOffX = 0.0;
		double GraphOffY = 0.0;
		double GraphNodeR = 6.0;
		// 选中节点的质性序偶缓存（kbase.object 单次约 160ms，不能每帧查）。
		// 每项 = {质性码, 质料类型("si"/"bytes"), 质料文本 或 目标SI, 目标名}
		struct QualityPair {
			unsigned int Q = 0;
			bool IsSI = false;
			unsigned int TargetSi = 0;
			std::string TargetName;
			std::string BytesText;
		};
		std::vector<QualityPair> SelPairs;
		unsigned int SelPairsSi = 0;		// 缓存属于哪个 SI（0=无缓存）
		unsigned int SelPairsCtx = 0;
		// si → ShowStream 名字缓存。选中节点时要解析它每个出向目标的
		// ShowStream，单次 kbase.object 约 160ms，10 条就是 1.6 秒，
		// 而且这些名字不会变——必须缓存，否则每次点选都卡一下。
		// 空串也记（表示查过但该对象没有 ShowStream），避免反复重查。
		std::map<unsigned int, std::string> SiShowNames;
	};

	// 页面键 ↔ 显示名（与前端 nav 的 data-view 一致）
	inline const char* PageLabel(const std::string& Key)
	{
		if (Key == "dashboard") return "仪表盘";
		if (Key == "kbase") return "知识库";
		if (Key == "solutions") return "解决方案";
		if (Key == "cases") return "内核快照";
		if (Key == "workspace") return "工作区";
		return "仪表盘";
	}

	// 一次数据页的取数结果
	struct PageData {
		bool Ok = false;
		std::string Message;
		std::string Dsv;
		unsigned int Rows = 0;
		unsigned int Ms = 0;
	};

	// 从 kbase.list 的 DSV 取 {name, context}。
	// 按表头名定位而不是按下标：上游列序变化时不会悄悄取错列。
	inline std::vector<std::pair<std::string, unsigned int>>
		ParseKbIndex(const std::string& Dsv)
	{
		std::vector<std::pair<std::string, unsigned int>> Out;
		std::vector<std::vector<std::string>> Rows;
		std::vector<std::string> Cur;
		std::string Fld;
		auto Flush = [&]() { Cur.push_back(Fld); Fld.clear(); };
		for (size_t I = 0; I < Dsv.size(); I++) {
			char C = Dsv[I];
			if (C == '\t') Flush();
			else if (C == '\n') { Flush(); Rows.push_back(Cur); Cur.clear(); }
			else if (C != '\r') Fld.push_back(C);
		}
		if (!Fld.empty() || !Cur.empty()) { Flush(); Rows.push_back(Cur); }
		if (Rows.empty()) return Out;

		unsigned int NameCol = UINT_MAX, CtxCol = UINT_MAX;
		for (unsigned int C = 0; C < Rows[0].size(); C++) {
			if (Rows[0][C] == "name") NameCol = C;
			if (Rows[0][C] == "context") CtxCol = C;
		}
		if (NameCol == UINT_MAX || CtxCol == UINT_MAX) return Out;

		for (unsigned int R = 1; R < Rows.size(); R++) {
			if (NameCol >= Rows[R].size() || CtxCol >= Rows[R].size()) continue;
			std::string Name = Rows[R][NameCol];
			unsigned int Ctx = (unsigned int)atoi(Rows[R][CtxCol].c_str());
			if (!Name.empty() && Ctx != 0) Out.push_back({ Name, Ctx });
		}
		return Out;
	}

	// GBK → UTF-8。
	// Windows 把 main(argc, argv) 按系统 ANSI 代码页解码（中文系统上是 GBK），
	// 而 daemon 返回的知识库名是 UTF-8。直接比字节永不相等——
	// 名字看着一字不差却匹配不上，只能靠转码解决。
	inline std::string GbkToUtf8(const std::string& In)
	{
		if (In.empty()) return In;
		int W = MultiByteToWideChar(936, 0, In.data(), (int)In.size(), nullptr, 0);
		if (W <= 0) return In;
		std::wstring Wide((size_t)W, L'\0');
		MultiByteToWideChar(936, 0, In.data(), (int)In.size(), &Wide[0], W);
		int U = WideCharToMultiByte(CP_UTF8, 0, Wide.data(), W, nullptr, 0, nullptr, nullptr);
		if (U <= 0) return In;
		std::string Out((size_t)U, '\0');
		WideCharToMultiByte(CP_UTF8, 0, Wide.data(), W, &Out[0], U, nullptr, nullptr);
		return Out;
	}

	// 质性码 → 可读名。
	// 质性码是「段基 + 段内偏移」，内核段基 0x10000、服务段基 0x80000。
	// 偏移量对应 IntentionalitySuperIndex 里的常量（见
	// Service_Base/h.cpp/ServiceIntentionalitySuperIndex.h）。
	// 未知码返回空串，调用方退化为显示数字 + 十六进制。
	inline const char* QualityName(unsigned int Q)
	{
		unsigned int Off = Q & 0xFFFFu;
		switch (Off) {
		case 0: return "ISIMI";
		case 1: return "One_SuperIndex";
		case 2: return "CannedData";
		case 3: return "SIIDI";
		case 4: return "ShowStream";
		case 5: return "MapTable";
		case 38: return "E_Belong_S";
		case 75: return "CoreKRSElementTable";
		case 76: return "CoreKRSMapTable";
		case 77: return "CoreKRSBaseInformation";
		default: return nullptr;
		}
	}

	// 质料字节流 → 可读文本。
	// 质料可能是名字（GBK/UTF-8 文本）、也可能是结构化二进制。
	// 判据：能全部按 GBK 解码成可打印字符就显示文本，否则显示十六进制。
	// 用 GBK 而不是 UTF-8 判断：本库的 ShowStream 质料是 GBK（实测
	// 65553 的 ShowStream 质料字节 = cfb5cdb3... 即「系统…」的 GBK）。
	inline std::string MaterialText(const std::string& Raw)
	{
		if (Raw.empty()) return "(空)";
		// 去掉尾部 NUL
		size_t N = Raw.size();
		while (N > 0 && Raw[N - 1] == '\0') N--;
		if (N == 0) return "(空)";
		std::string T = Raw.substr(0, N);
		int W = MultiByteToWideChar(936, 0, T.data(), (int)T.size(), nullptr, 0);
		if (W > 0) {
			std::wstring Wide((size_t)W, L'\0');
			MultiByteToWideChar(936, 0, T.data(), (int)T.size(), &Wide[0], W);
			// 全部字符都必须可打印，否则视为二进制
			bool Printable = true;
			for (wchar_t C : Wide) {
				if (C < 0x20 && C != L'\t') { Printable = false; break; }
			}
			if (Printable) {
				int U = WideCharToMultiByte(CP_UTF8, 0, Wide.data(), W,
					nullptr, 0, nullptr, nullptr);
				if (U > 0) {
					std::string Out((size_t)U, '\0');
					WideCharToMultiByte(CP_UTF8, 0, Wide.data(), W,
						&Out[0], U, nullptr, nullptr);
					return "\"" + Out + "\"";
				}
			}
		}
		// 二进制：显示十六进制（最多 32 字节）
		std::string Hex;
		char Buf[4];
		for (size_t I = 0; I < T.size() && I < 32; I++) {
			snprintf(Buf, sizeof(Buf), "%02X", (unsigned char)T[I]);
			Hex += Buf;
			if (I + 1 < T.size() && I + 1 < 32) Hex += ' ';
		}
		if (T.size() > 32) Hex += " …";
		return "hex[" + std::to_string((unsigned int)T.size()) + "] " + Hex;
	}

	// 把一条命令施加到状态上。返回 true 表示状态有变化（需要重建树）。
	inline bool ApplyCommand(State& St, const std::string& Cmd)
	{
		// nav.<页面>：切换当前页。
		// 先判 nav 再判 kb.open，否则 nav 命令会被 kb 分支当成「未识别」。
		if (Cmd.compare(0, 4, "nav.") == 0) {
			std::string Key = Cmd.substr(4);
			static const char* Valid[] = {
				"dashboard", "kbase", "solutions", "cases", "workspace" };
			bool Ok = false;
			for (const char* V : Valid) if (Key == V) { Ok = true; break; }
			if (!Ok) {
				printf("QaGui: 未知页面：%s\n", Key.c_str());
				fflush(stdout);
				return false;
			}
			if (St.Page == Key) return false;	// 已在该页，无需重建
			St.Page = Key;
			printf("QaGui: 切换页面 → %s\n", PageLabel(Key));
			fflush(stdout);
			return true;
		}

		// sol.sel:<下标>：选中某份方案（目录扫描结果排序后的序号）
		if (Cmd.compare(0, 8, "sol.sel:") == 0) {
			size_t I = (size_t)atoi(Cmd.c_str() + 8);
			if (St.SolSel == I) return false;
			St.SolSel = I;
			printf("QaGui: 选中方案 #%u%c", (unsigned int)I, 10);
			fflush(stdout);
			return true;
		}

		// graph.reset：复位平移与缩放
		if (Cmd == "graph.reset") {
			St.GraphPanX = 0.0;
			St.GraphPanY = 0.0;
			St.GraphZoom = 1.0;
			printf("QaGui: 图谱复位\n");
			fflush(stdout);
			return true;
		}

		// kb.mode.<graph|table>：知识库页的视图切换
		if (Cmd.compare(0, 8, "kb.mode.") == 0) {
			std::string M = Cmd.substr(8);
			if (M != "graph" && M != "table") return false;
			if (St.KbMode == M) return false;
			St.KbMode = M;
			printf("QaGui: 知识库视图 → %s\n", M.c_str());
			fflush(stdout);
			return true;
		}

		// kb.sel:<context>：选中某个知识库
		if (Cmd.compare(0, 7, "kb.sel:") == 0) {
			unsigned int C = (unsigned int)atoi(Cmd.c_str() + 7);
			if (C == 0 || St.KbCtx == C) return false;
			St.KbCtx = C;
			printf("QaGui: 选中知识库 context=%u\n", C);
			fflush(stdout);
			return true;
		}

		// kb.obj:<si>：选中某个对象（右侧展示它的全表）
		if (Cmd.compare(0, 7, "kb.obj:") == 0) {
			unsigned int Si = (unsigned int)atoi(Cmd.c_str() + 7);
			if (Si == 0 || St.KbObj == Si) return false;
			St.KbObj = Si;
			printf("QaGui: 选中对象 si=%u\n", Si);
			fflush(stdout);
			return true;
		}

		// kb.objname:<名字>：FromTable 的可点击列只能把「单元格值」拼进 cmd，
		// 拿不到 si，所以这里按名字回查。
		// si 从名字里解析：kbase.objects 的 name 通常是「类型 131072」这种，
		// 末尾数字就是 si；解析不出就说明上游命名变了，必须报出来而不是静默失败。
		if (Cmd.compare(0, 11, "kb.objname:") == 0) {
			std::string Nm = Cmd.substr(11);
			unsigned int Si = 0;
			// 从末尾往前找连续数字
			size_t E = Nm.size();
			while (E > 0 && (Nm[E - 1] < '0' || Nm[E - 1] > '9')) E--;
			size_t B = E;
			while (B > 0 && Nm[B - 1] >= '0' && Nm[B - 1] <= '9') B--;
			if (E > B) Si = (unsigned int)atoi(Nm.substr(B, E - B).c_str());
			if (Si == 0) {
				printf("QaGui: 无法从名字解析 si：%s\n", Nm.c_str());
				fflush(stdout);
				return false;
			}
			if (St.KbObj == Si) return false;
			St.KbObj = Si;
			printf("QaGui: 选中对象 si=%u（来自名字）\n", Si);
			fflush(stdout);
			return true;
		}

		const std::string Prefix = "kb.open:";
		if (Cmd.compare(0, Prefix.size(), Prefix) != 0) {
			printf("QaGui: 未识别的命令：%s\n", Cmd.c_str());
			fflush(stdout);
			return false;
		}
		std::string Name = Cmd.substr(Prefix.size());
		// 命令行参数是 GBK、鼠标点击来的命令本来就是 UTF-8。
		// 两次尝试而不是硬编码哪一个：来源不同，编码就不同。
		std::string NameUtf8 = GbkToUtf8(Name);
		unsigned int Ctx = 0;
		std::string Hit;
		for (const auto& KV : St.KbIndex) {
			if (KV.first == NameUtf8) { Ctx = KV.second; Hit = KV.first; break; }
		}
		if (Ctx == 0) {
			for (const auto& KV : St.KbIndex) {
				if (KV.first == Name) { Ctx = KV.second; Hit = KV.first; break; }
			}
		}
		if (Ctx == 0) {
			// 找不到必须是可见的失败：静默不做事会让人以为「点了没反应」
			printf("QaGui: 打开失败：知识库「%s」不在列表里\n", Name.c_str());
			fflush(stdout);
			return false;
		}
		// 同一个库只开一页：重复点击会堆出一串同名标签
		for (const auto& P : St.Pages) {
			if (P.IsKbObjects && P.Params.size() >= 1) {
				// Params[0] = Order{name,context} —— 直接看 Id 更省事
			}
			if (P.Id == "kb.objects." + std::to_string(Ctx)) {
				printf("QaGui: 该库的对象页已打开（context=%u）\n", Ctx);
				fflush(stdout);
				return false;
			}
		}

		PageReq R;
		R.Op = "kbase.objects";
		R.Params.push_back(QaGuiSvc::MkOrder({
			QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(Ctx) }));
		R.Title = Hit + " 的对象";
		R.Id = "kb.objects." + std::to_string(Ctx);
		R.IsKbObjects = true;
		St.Pages.push_back(R);
		printf("QaGui: 打开「%s」的对象页（context=%u）\n", Hit.c_str(), Ctx);
		fflush(stdout);
		return true;
	}
}