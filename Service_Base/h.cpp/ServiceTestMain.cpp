#include"All_Service_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<cstring>
#include<fstream>
#include<share.h>
#include<io.h>
#include<fcntl.h>
#include<cstdlib>

namespace {
	using namespace Q_A;

	void MakeUIntE(unsigned int V, Element& Out)
	{
		NewUIntElementFunction(EmptyElement, Out);
		GetUIntElement(Out) = V;
	}

	void MakeBoolE(bool V, Element& Out)
	{
		NewBoolElementFunction(EmptyElement, Out);
		GetBoolElement(Out) = V;
	}

	void MakeBytesE(const char* Data, unsigned int Size, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Size;
		ResizeElementFunction(U, Out);
		if (Size) {
			memcpy_s(Out.KeySpace, Out.Size, Data, Size);
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	// {类型码,内容} → 类型包（调 ServicePackFunction）。
	void Pack(unsigned int Tag, Element& Content, Element& Pkg)
	{
		Element Domain, U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(Tag, GetEleOrder(Domain, 0));
		GetEleOrder(Domain, 1) |= Content;
		ServicePackFunction(Domain, Pkg);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
	}

	// 元素序（子类型包按引用装入）→ Order 类型包。
	void PackOrder(Element& Children, Element& Pkg)
	{
		Element Domain;
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(4, GetEleOrder(Domain, 0));
		GetEleOrder(Domain, 1) |= Children;
		ServicePackFunction(Domain, Pkg);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
	}
}

// ===== Engine buffer free-watch (debug probe) =====
// Global deallocation overrides: any release path (ReleaseElementFunction,
// ~Element, direct delete[]) freeing the watched engine buffer logs a
// stack fingerprint for offline symbolization via Service_Base.map.
static void SvcWatchFree(void* P)
{
	if (P != nullptr && P == Q_A::gESMWatchedBuf) {
		void* Frames[24];
		USHORT N = CaptureStackBackTrace(1, 24, Frames, nullptr);
		fprintf(stderr, "[ENGREL] free ks=%p base=%p n=%u", P,
			(void*)GetModuleHandleA(nullptr), (unsigned int)N);
		for (USHORT I = 0; I < N; I++) fprintf(stderr, " %p", Frames[I]);
		fprintf(stderr, "%c", 10);
		fflush(stderr);
		Q_A::gESMWatchedBuf = nullptr;
	}
}

void operator delete(void* P) noexcept { SvcWatchFree(P); free(P); }
void operator delete(void* P, std::size_t) noexcept { SvcWatchFree(P); free(P); }
void operator delete[](void* P) noexcept { SvcWatchFree(P); free(P); }
void operator delete[](void* P, std::size_t) noexcept { SvcWatchFree(P); free(P); }

int main(int argc, char** argv)
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根）。
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of("\\/");
			if (Pos != std::string::npos) {
				Dir.resize(Pos);
				SetCurrentDirectoryA(Dir.c_str());
			}
		}
	}

	bool SandboxMode = false;
	for (int I = 1; I < argc; I++) {
		if (strcmp(argv[I], "--sandbox") == 0) SandboxMode = true;
	}
	for (int I = 1; I < argc; I++) {
		if (strcmp(argv[I], "--daemon") == 0) { FILE* _DF = _fsopen("daemon_err.log", "a", _SH_DENYNO); if (_DF) { _dup2(_fileno(_DF), _fileno(stderr)); } return Q_A::ServiceDaemonMain(SandboxMode); }
	}

	std::cout << std::unitbuf;
	std::cout << "Service_Base generator/tests\n";
	bool Ok = true;

	bool GenResult = Q_A::ServiceGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "ServiceGenerateKRSData: " << (GenResult ? "PASS" : "FAIL") << "\n";
	Ok = Ok && GenResult;

	bool AssistGenResult = Q_A::AssistGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "AssistGenerateKRSData: " << (AssistGenResult ? "PASS" : "FAIL") << "\n";
	Ok = Ok && AssistGenResult;

	// ===== 请求-响应文件回环测试 =====
	const std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange_Test";
	CreateDirectoryA(ExchangeDir.c_str(), nullptr);
	CreateDirectoryA((ExchangeDir + "\\requests").c_str(), nullptr);
	CreateDirectoryA((ExchangeDir + "\\responses").c_str(), nullptr);

	// 1. 构造请求类型包：Order[3]{seq=42, op="service.echo", params={{who,"devin"}}}
	Element SeqC, OpC, WhoNameC, WhoValC;
	MakeUIntE(42, SeqC);
	MakeBytesE("service.echo", 13, OpC);
	MakeBytesE("who", 4, WhoNameC);
	MakeBytesE("devin", 6, WhoValC);

	Element SeqPkg, OpPkg, WhoNamePkg, WhoValPkg, PairPkg, ParamsPkg, ParamsOrder, ReqRoot, ReqPkg;
	Pack(2, SeqC, SeqPkg);
	Pack(3, OpC, OpPkg);
	Pack(3, WhoNameC, WhoNamePkg);
	Pack(3, WhoValC, WhoValPkg);

	// params = Order[1]{ Order[2]{whoPkg, devinPkg} }
	{
		Element PairOrder;
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, PairOrder);	// 序偶本体
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PairOrder, 0) &= WhoNamePkg;
		GetEleOrder(PairOrder, 1) &= WhoValPkg;
		PackOrder(PairOrder, PairPkg);
		ReleaseElementFunction(EmptyElement, PairOrder);
	}
	{
		Element U;
		MakeUIntE(1, U);
		UIntNewElementOrderFunction(U, ParamsOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(ParamsOrder, 0) &= PairPkg;
		PackOrder(ParamsOrder, ParamsPkg);
	}
	{
		Element U;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, ReqRoot);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(ReqRoot, 0) &= SeqPkg;
		GetEleOrder(ReqRoot, 1) &= OpPkg;
		GetEleOrder(ReqRoot, 2) &= ParamsPkg;
		PackOrder(ReqRoot, ReqPkg);
	}

	// 2. 编码 → 加文件帧头写 .req
	{
		Element EncDomain, EncStream;
		Element U;
		MakeUIntE(1, U);
		UIntNewElementOrderFunction(U, EncDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(EncDomain, 0) |= ReqPkg;
		ServiceEncodeFunction(EncDomain, EncStream);
		ZeroElementFunction(EmptyElement, GetEleOrder(EncDomain, 0));
		ReleaseElementFunction(EmptyElement, EncDomain);

		std::string File;
		unsigned int V = 0x51535251;	// QSRQ
		File.append((char*)&V, (char*)&V + 4);
		V = 1;
		File.append((char*)&V, (char*)&V + 4);
		File.append(EncStream.KeySpace, EncStream.KeySpace + EncStream.Size);
		ReleaseElementFunction(EmptyElement, EncStream);

		std::ofstream Out(ExchangeDir + "\\requests\\42.req",
			std::ios::binary | std::ios::trunc);
		Out.write(File.data(), (std::streamsize)File.size());
		Out.close();
	}
	ReleaseElementFunction(EmptyElement, SeqC);
	ReleaseElementFunction(EmptyElement, OpC);
	ReleaseElementFunction(EmptyElement, WhoNameC);
	ReleaseElementFunction(EmptyElement, WhoValC);

	// 3. ServiceRequestNext 认领
	Element DirC, TimeoutC, NxDomain, NxRange;
	MakeBytesE(ExchangeDir.c_str(), (unsigned int)ExchangeDir.size() + 1, DirC);
	MakeUIntE(0, TimeoutC);
	{
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, NxDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(NxDomain, 0) |= DirC;
		GetEleOrder(NxDomain, 1) |= TimeoutC;
	}
	ServiceRequestNextFunction(NxDomain, NxRange);
	ZeroElementFunction(EmptyElement, GetEleOrder(NxDomain, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(NxDomain, 1));
	ReleaseElementFunction(EmptyElement, NxDomain);

	bool Found = GetBoolElement(GetEleOrder(NxRange, 0));
	std::cout << "ServiceRequestNext found: " << (Found ? "PASS" : "FAIL") << "\n";
	Ok = Ok && Found;

	// 4. ServiceField 提取 op/who
	if (Found) {
		Element& Req = GetEleOrder(NxRange, 1);

		Element NameC, FDomain, OpOut;
		MakeBytesE("op", 3, NameC);
		{
			Element U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, FDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(FDomain, 0) |= Req;
			GetEleOrder(FDomain, 1) |= NameC;
		}
		ServiceFieldFunction(FDomain, OpOut);
		bool OpOk = OpOut.Size == 13 && memcmp(OpOut.KeySpace, "service.echo", 13) == 0;
		std::cout << "ServiceField op: " << (OpOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && OpOk;
		ReleaseElementFunction(EmptyElement, OpOut);
		ReleaseElementFunction(EmptyElement, NameC);
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
		ReleaseElementFunction(EmptyElement, FDomain);

		Element WhoC, WDomain, WhoOut;
		MakeBytesE("who", 4, WhoC);
		{
			Element U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, WDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(WDomain, 0) |= Req;
			GetEleOrder(WDomain, 1) |= WhoC;
		}
		ServiceFieldFunction(WDomain, WhoOut);
		bool WhoOk = WhoOut.Size == 6 && memcmp(WhoOut.KeySpace, "devin", 6) == 0;
		std::cout << "ServiceField who: " << (WhoOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && WhoOk;
		ReleaseElementFunction(EmptyElement, WhoOut);
		ReleaseElementFunction(EmptyElement, WhoC);
		ZeroElementFunction(EmptyElement, GetEleOrder(WDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(WDomain, 1));
		ReleaseElementFunction(EmptyElement, WDomain);

		// 5. 组响应 Order[3]{ok=true, payload=echo流, err=""} → ServiceRespond
		Element OkC, PayC, ErrC, OkPkg, PayPkg, ErrPkg, RespOrder;
		MakeBoolE(true, OkC);
		MakeBytesE("echo:devin", 11, PayC);
		MakeBytesE("", 1, ErrC);
		Pack(1, OkC, OkPkg);
		Pack(3, PayC, PayPkg);
		Pack(3, ErrC, ErrPkg);
		{
			Element U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, RespOrder);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(RespOrder, 0) &= OkPkg;
			GetEleOrder(RespOrder, 1) &= PayPkg;
			GetEleOrder(RespOrder, 2) &= ErrPkg;
		}

		Element RDomain, RBool;
		{
			Element U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, RDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(RDomain, 0) |= DirC;
			GetEleOrder(RDomain, 1) |= Req;
			GetEleOrder(RDomain, 2) |= RespOrder;
		}
		ServiceRespondFunction(RDomain, RBool);
		bool RspOk = GetBoolElement(RBool);
		std::cout << "ServiceRespond: " << (RspOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && RspOk;

		// 6. 校验 .rsp 文件可解码且 seq=42/ok=1
		std::ifstream In(ExchangeDir + "\\responses\\42.rsp", std::ios::binary);
		std::string RspFile((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
		In.close();
		bool FileOk = RspFile.size() > 8 &&
			*(unsigned int*)RspFile.data() == 0x51535250;
		Element RspStream, RspPkg;
		MakeBytesE(RspFile.data() + 8, (unsigned int)RspFile.size() - 8, RspStream);
		try {
			Element DDomain;
			Element U;
			MakeUIntE(1, U);
			UIntNewElementOrderFunction(U, DDomain);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(DDomain, 0) |= RspStream;
			ServiceDecodeFunction(DDomain, RspPkg);
			ZeroElementFunction(EmptyElement, GetEleOrder(DDomain, 0));
			ReleaseElementFunction(EmptyElement, DDomain);

			Element& RspRoot = GetEleOrder(RspPkg, 1);
			bool SeqOk = GetUIntElement(GetEleOrder(GetEleOrder(RspRoot, 0), 1)) == 42;
			bool OkOk = GetBoolElement(GetEleOrder(GetEleOrder(RspRoot, 1), 1)) == true;
			FileOk = FileOk && SeqOk && OkOk;
			ReleaseElementFunction(EmptyElement, RspPkg);
		}
		catch (...) {
			FileOk = false;
		}
		ReleaseElementFunction(EmptyElement, RspStream);
		std::cout << "Response file decode: " << (FileOk ? "PASS" : "FAIL") << "\n";
		Ok = Ok && FileOk;

		ReleaseElementFunction(EmptyElement, OkC);
		ReleaseElementFunction(EmptyElement, PayC);
		ReleaseElementFunction(EmptyElement, ErrC);
		ReleaseElementFunction(EmptyElement, RespOrder);
		ReleaseElementFunction(EmptyElement, RDomain);
		ReleaseElementFunction(EmptyElement, RBool);
	}

	ReleaseElementFunction(EmptyElement, ReqPkg);
	ReleaseElementFunction(EmptyElement, NxRange);
	ReleaseElementFunction(EmptyElement, DirC);
	ReleaseElementFunction(EmptyElement, TimeoutC);

	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}
