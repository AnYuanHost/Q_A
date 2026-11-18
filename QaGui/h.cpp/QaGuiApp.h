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

	// 界面状态：全部是纯数据，不含 Element
	struct State {
		std::vector<PageReq> Pages;
		// kbase.list 的名字→context 索引，供 kb.open: 命令回查
		std::vector<std::pair<std::string, unsigned int>> KbIndex;
	};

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

	// 把一条命令施加到状态上。返回 true 表示状态有变化（需要重建树）。
	inline bool ApplyCommand(State& St, const std::string& Cmd)
	{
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