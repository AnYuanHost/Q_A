#include"All_Service_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<cstring>

// 服务常驻进程：持续认领交换目录请求并按 op 路由响应。
// 与 KRS/Data/KRS_Solution/ServiceInspireLoop.lan 脚本同构的宿主实现；
// 引擎侧解法装载接通后由脚本承担本循环。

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

	void PackOrder(Element& Children, Element& Pkg)
	{
		Pack(4, Children, Pkg);
	}

	// {名包,值包} 序偶类型包（params 表项同构）。
	void PackPair(const char* Name, Element& ValPkg, Element& PairPkg)
	{
		Element NameC, NamePkg, PairOrder;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Pack(3, NameC, NamePkg);
		ReleaseElementFunction(EmptyElement, NameC);
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, PairOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PairOrder, 0) &= NamePkg;
		GetEleOrder(PairOrder, 1) &= ValPkg;
		PackOrder(PairOrder, PairPkg);
		ReleaseElementFunction(EmptyElement, PairOrder);
	}

	void SvcField(Element& Req, const char* Name, Element& Out)
	{
		Element NameC, FDomain;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, FDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(FDomain, 0) |= Req;
		GetEleOrder(FDomain, 1) |= NameC;
		ServiceFieldFunction(FDomain, Out);
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
		ReleaseElementFunction(EmptyElement, FDomain);
		ReleaseElementFunction(EmptyElement, NameC);
	}

	void SvcRespond(Element& DirC, Element& Req, bool Ok, Element& PayPkg, const char* Err)
	{
		Element OkC, ErrC, OkPkg, ErrPkg, RespOrder;
		MakeBoolE(Ok, OkC);
		MakeBytesE(Err, (unsigned int)strlen(Err) + 1, ErrC);
		Pack(1, OkC, OkPkg);
		Pack(3, ErrC, ErrPkg);
		ReleaseElementFunction(EmptyElement, OkC);
		ReleaseElementFunction(EmptyElement, ErrC);
		Element U;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, RespOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(RespOrder, 0) &= OkPkg;
		GetEleOrder(RespOrder, 1) &= PayPkg;
		GetEleOrder(RespOrder, 2) &= ErrPkg;

		Element RDomain, RBool;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, RDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(RDomain, 0) |= DirC;
		GetEleOrder(RDomain, 1) |= Req;
		GetEleOrder(RDomain, 2) |= RespOrder;
		ServiceRespondFunction(RDomain, RBool);
		ReleaseElementFunction(EmptyElement, RBool);
		ReleaseElementFunction(EmptyElement, RDomain);
		ReleaseElementFunction(EmptyElement, RespOrder);
	}
}

namespace Q_A {

	// 服务守护入口：返回进程退出码。inspect.snapshot 返回运行时快照序偶表。
	int ServiceDaemonMain()
	{
		const std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
		CreateDirectoryA(ExchangeDir.c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\requests").c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\responses").c_str(), nullptr);
		const unsigned long long T0 = GetTickCount64();
		unsigned int Served = 0;
		std::cout << std::unitbuf;
		std::cout << "ServiceDaemon listening: " << ExchangeDir << "\n";

		Element DirC;
		MakeBytesE(ExchangeDir.c_str(), (unsigned int)ExchangeDir.size() + 1, DirC);

		bool Exit = false;
		while (!Exit) {
			Element TimeoutC, NxDomain, NxRange;
			MakeUIntE(500, TimeoutC);
			{
				Element U;
				MakeUIntE(2, U);
				UIntNewElementOrderFunction(U, NxDomain);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(NxDomain, 0) |= DirC;
				GetEleOrder(NxDomain, 1) |= TimeoutC;
			}
			ServiceRequestNextFunction(NxDomain, NxRange);
			ReleaseElementFunction(EmptyElement, TimeoutC);
			ReleaseElementFunction(EmptyElement, NxDomain);

			Element& FoundE = GetEleOrder(NxRange, 0);
			bool Found = FoundE.Size != 0 && FoundE.KeySpace != nullptr && GetBoolElement(FoundE);
			if (!Found) {
				ReleaseElementFunction(EmptyElement, NxRange);
				continue;
			}
			Served++;
			Element& Req = GetEleOrder(NxRange, 1);

			Element OpOut;
			SvcField(Req, "op", OpOut);
			std::string Op = OpOut.KeySpace ? std::string(OpOut.KeySpace, OpOut.Size - 1) : "";

			bool Ok = true;
			Element PayPkg;
			const char* Err = "";
			if (Op == "service.ping") {
				Element PayC;
				MakeBytesE("pong", 5, PayC);
				Pack(3, PayC, PayPkg);
				ReleaseElementFunction(EmptyElement, PayC);
			}
			else if (Op == "service.echo") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				Pack(4, ParamsOut, PayPkg);
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "inspect.snapshot") {
				unsigned int KrsObjects = 0;
				for (const char* Pat : { "..\\..\\KRS\\Service_KRS\\*.txt", "..\\..\\KRS\\KRS_Base\\*.txt" }) {
					WIN32_FIND_DATAA Fd;
					HANDLE H = FindFirstFileA(Pat, &Fd);
					if (H != INVALID_HANDLE_VALUE) {
						do { KrsObjects++; } while (FindNextFileA(H, &Fd));
						FindClose(H);
					}
				}
				Element UpC, SvC, KoC, RtC, NtC, UpPkg, SvPkg, KoPkg, RtPkg, NtPkg;
				MakeUIntE((unsigned int)((GetTickCount64() - T0) / 1000), UpC);
				MakeUIntE(Served, SvC);
				MakeUIntE(KrsObjects, KoC);
				MakeBytesE("service-daemon", 15, RtC);
				MakeBytesE("kernel service alive", 21, NtC);
				Pack(2, UpC, UpPkg); Pack(2, SvC, SvPkg); Pack(2, KoC, KoPkg);
				Pack(3, RtC, RtPkg); Pack(3, NtC, NtPkg);
				Element P0, P1, P2, P3, P4, Payload;
				PackPair("uptimeSec", UpPkg, P0);
				PackPair("served", SvPkg, P1);
				PackPair("krsObjects", KoPkg, P2);
				PackPair("runtime", RtPkg, P3);
				PackPair("note", NtPkg, P4);
				Element U;
				MakeUIntE(5, U);
				UIntNewElementOrderFunction(U, Payload);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(Payload, 0) &= P0;
				GetEleOrder(Payload, 1) &= P1;
				GetEleOrder(Payload, 2) &= P2;
				GetEleOrder(Payload, 3) &= P3;
				GetEleOrder(Payload, 4) &= P4;
				Pack(4, Payload, PayPkg);
				ReleaseElementFunction(EmptyElement, UpC);
				ReleaseElementFunction(EmptyElement, SvC);
				ReleaseElementFunction(EmptyElement, KoC);
				ReleaseElementFunction(EmptyElement, RtC);
				ReleaseElementFunction(EmptyElement, NtC);
				ReleaseElementFunction(EmptyElement, UpPkg);
				ReleaseElementFunction(EmptyElement, SvPkg);
				ReleaseElementFunction(EmptyElement, KoPkg);
				ReleaseElementFunction(EmptyElement, RtPkg);
				ReleaseElementFunction(EmptyElement, NtPkg);
				ReleaseElementFunction(EmptyElement, Payload);
			}
			else if (Op == "service.shutdown") {
				Element PayC;
				MakeBytesE("bye", 4, PayC);
				Pack(3, PayC, PayPkg);
				ReleaseElementFunction(EmptyElement, PayC);
				Exit = true;
			}
			else {
				Ok = false;
				Err = "unknown_op";
				Pack(3, OpOut, PayPkg);	// 回显 op 名
			}

			SvcRespond(DirC, Req, Ok, PayPkg, Err);
			std::cout << "served op=" << Op << " (total " << Served << ")\n";
			ReleaseElementFunction(EmptyElement, PayPkg);
			ReleaseElementFunction(EmptyElement, OpOut);
			ReleaseElementFunction(EmptyElement, NxRange);
		}
		ReleaseElementFunction(EmptyElement, DirC);
		std::cout << "ServiceDaemon exit, served=" << Served << "\n";
		return 0;
	}
}
