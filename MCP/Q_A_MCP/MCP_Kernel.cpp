#include"MCP_Kernel.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Fast_CMD/h.cpp/Initialize_CMD.h"
#include"Fast_CMD/h.cpp/Main_CMD.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include<sstream>
#include <windows.h>

namespace mcp {

static Q_A::Element g_Environment;
static bool g_Initialized = false;

// KRS ShowStream names are stored in GBK (system ANSI codepage); convert to
// UTF-8 so MCP clients (which expect UTF-8 JSON) render them correctly.
static std::string ToUtf8(const char* s) {
	if (!s || !*s) return "";
	int wlen = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
	if (wlen <= 1) return s;
	std::wstring w((size_t)wlen - 1, 0);
	MultiByteToWideChar(CP_ACP, 0, s, -1, &w[0], wlen);
	int ulen = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
	if (ulen <= 1) return s;
	std::string u((size_t)ulen - 1, 0);
	WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &u[0], ulen, NULL, NULL);
	return u;
}

static void SetText(mcpjson::Value& result, const std::string& text, bool isError) {
	mcpjson::Value content = mcpjson::Array();
	mcpjson::Value item = mcpjson::Object();
	item.Set("type", "text");
	item.Set("text", text);
	content.arr.push_back(std::move(item));
	result.Set("content", content);
	result.Set("isError", isError);
}

bool KernelStartup(mcpjson::Value& result) {
	if (g_Initialized) {
		SetText(result, "kernel already initialized", false);
		return true;
	}
	try {
		Q_A::InitializeStaticEnvironmentElementFunction(Q_A::EmptyElement, Q_A::EmptyElement);
		Q_A::MainInitializeFunction(Q_A::EmptyElement, g_Environment);
		Q_A::InitiatorProcedureMainFunction(g_Environment, Q_A::EmptyElement);
		Q_A::ConstructEnvironmentMainFunction(Q_A::EmptyElement, g_Environment);
		g_Initialized = true;
		SetText(result, "kernel initialized", false);
		return true;
	}
	catch (...) {
		SetText(result, "kernel startup failed (exception)", true);
		return true;
	}
}

bool KernelShutdown(mcpjson::Value& result) {
	if (!g_Initialized) {
		SetText(result, "kernel not initialized", false);
		return true;
	}
	try {
		Q_A::MainRecycleFunction(Q_A::EmptyElement, g_Environment);
		Q_A::RecycleStaticEnvironmentElementFunction(Q_A::EmptyElement, Q_A::EmptyElement);
		g_Initialized = false;
		SetText(result, "kernel recycled", false);
		return true;
	}
	catch (...) {
		SetText(result, "kernel shutdown failed (exception)", true);
		return true;
	}
}

bool KernelBootstrapTest(mcpjson::Value& result) {
	// Bootstrap_Base is a standalone plugin (Application/DynamicLibrary) and is not
	// linked into Q_A_MCP. See MCP/README.md "Bootstrap extension guide".
	SetText(result,
		"bootstrap_test: Bootstrap_Base is a standalone plugin project and is not linked into Q_A_MCP. "
		"Build Bootstrap_Base (Application config) and run BootstrapTestMain.exe, or add Bootstrap_Base "
		"sources/library references to the MCP project and rebuild.",
		false);
	return true;
}

bool KernelSingleMatch(mcpjson::Value& result) {
	SetText(result,
		"single_match: see bootstrap_test notes. SingleMatch lives in Bootstrap_Base; "
		"link Bootstrap_Base into MCP to enable it.",
		false);
	return true;
}

bool KernelDictionariesLoad(mcpjson::Value& result) {
	if (!g_Initialized) {
		SetText(result, "kernel not initialized; run kernel_startup first", true);
		return true;
	}
	// kernel_startup already runs InitiatorProcedureMain, which is
	// OpenIntentionalitySuperIndexDictionaries + IntentionalityManageLoad.
	// Re-running it would re-login the same SubEES (non-idempotent), so this
	// tool reports state instead of loading again.
	SetText(result, "intentionality super-index dictionaries were already loaded during kernel_startup (InitiatorProcedureMain)", false);
	return true;
}

// Mirrors Intentionality_CMD.cpp IntentionalityCMDShowAllIntentionalityMainFunction,
// minus the interactive getchar()/system("cls") paging and stdout output:
// iterates the IntentionalitySuperIndexManager over allocated super-indexes,
// reads each object from the CoreKRS SubEES, and extracts its ShowStream name.
bool KernelIntentionalityShow(mcpjson::Value& result) {
	if (!g_Initialized) {
		SetText(result, "kernel not initialized; run kernel_startup first", true);
		return true;
	}
	try {
		using namespace Q_A;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element IndexElement;
		NewUIntElementFunction(EmptyElement, IndexElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ShowSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

		// Environment slots were filled by ConstructEnvironmentMain during kernel_startup.
		Element& EES = GetEleOrder(g_Environment, Environment::EES);
		Element& CoreKRSSuperIndex = GetEleOrder(g_Environment, Environment::CoreKRSSuperIndex);
		Element& Manager = GetEleOrder(g_Environment, Environment::IntentionalityManager);

		Element SuperIndex;
		Element NextSuperIndex;
		Element Object;
		Element Information;

		mcpjson::Value items = mcpjson::Array();
		unsigned int count = 0;
		std::ostringstream text;

		FirstSuperIndexIntentionalitySuperIndexManagerFunction(Manager, SuperIndex);

		while (true) {
			GetEleOrder(ParaOrder, 0) |= SuperIndex;
			GetEleOrder(ParaOrder, 1) |= Manager;
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			count++;

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= SuperIndex;
			GetEleOrder(ParaOrder, 2) |= EES;
			ReadElementEnvironmentSearcherFunction(ParaOrder, Object);

			SuperIndexToUIntFunction(SuperIndex, UIntElement);

			std::string show;
			GetEleOrder(ParaPair, 0) |= ShowSuperIndex;
			GetEleOrder(ParaPair, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaPair, IndexElement);
			if (GetUIntElement(IndexElement) != UINT_MAX) {
				GetEleOrder(ParaPair, 0) |= IndexElement;
				GetEleOrder(ParaPair, 1) |= Object;
				ReadIntentionalityObjectFunction(ParaPair, Information);
				if (!NullElementSetTest(Information, NullElementSet) && Information.KeySpace) {
					show = ToUtf8(Information.KeySpace);
				}
				ZeroElementFunction(EmptyElement, Information);
			}

			mcpjson::Value item = mcpjson::Object();
			item.Set("superIndex", (int)GetUIntElement(UIntElement));
			item.Set("show", show);
			items.arr.push_back(std::move(item));

			text << GetUIntElement(UIntElement) << "\t" << show << "\n";

			ZeroElementFunction(EmptyElement, Object);

			GetEleOrder(ParaOrder, 0) |= SuperIndex;
			GetEleOrder(ParaOrder, 1) |= Manager;
			NextSuperIndexIntentionalitySuperIndexManagerFunction(ParaOrder, NextSuperIndex);

			ReleaseElementFunction(EmptyElement, SuperIndex);
			SuperIndex &= NextSuperIndex;
		}

		std::string summary = "intentionality object count: " + std::to_string(count) + "\n" + text.str();
		mcpjson::Value content = mcpjson::Array();
		mcpjson::Value ci = mcpjson::Object();
		ci.Set("type", "text");
		ci.Set("text", summary);
		content.arr.push_back(std::move(ci));
		result.Set("content", content);
		result.Set("isError", false);
		result.Set("count", (int)count);
		result.Set("items", items);
		return true;
	}
	catch (...) {
		SetText(result, "intentionality_show threw exception", true);
		return true;
	}
}

}