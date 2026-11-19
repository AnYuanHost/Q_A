#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

#include"Language/h.cpp/All_Language.h"

#include"Solution/h.cpp/All_Solution.h"
#include"ServiceObjectIO.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<fstream>

namespace Q_A {
	using namespace SvcObjIO;

	// 服务库通用映射符号表的名字集（提到文件级：增量追加需要在另一个作用域用它）
	static const char* const SvcKrsSymbolNames[] = {
		"ServicePack",
		"ServiceEncode",
		"ServiceDecode",
		"ServiceRequestNext",
		"ServiceRespond",
		"ServiceField",
		"ServiceOrderItem",
		"ServiceOrderItemKeep",
		"ServiceFieldEq",
		"ServiceResponseMake",
		"ServiceOr",
		"ServiceNot",
		"ServiceAnd",
		"ServiceKBaseList",
		"UiDataFetch",
		"ServiceKBaseObjects",
		"ServiceInspectContexts",
		"ServiceInspectQFlow",
		"ServiceInspectMachine",
		"ServiceRouteLoad",
		"ServiceRouteFilter",
		"ServiceRouteMatch",
		"ServiceRouteDomain",
	};
	constexpr unsigned int SvcKrsSymbolCount =
		sizeof(SvcKrsSymbolNames) / sizeof(SvcKrsSymbolNames[0]);

	// 符号表已存在时的增量追加。
	// 为什么必须做：ServiceKRSData 在表已存在时整体 skip，新增原语（如
	// UiDataFetch）永远进不了 524293，UMSO 就按名解析不到——脚本节点空转后
	// 标 done，输出槽一动不动（静默失败）。
	// 返回 true 表示**改写过**表（调用方据此决定是否落盘）。
	static bool SvcKrsSymbolAppend(Element& Mat, unsigned int MapType)
	{
		if (Mat.KeySpace == nullptr || Mat.Size < sizeof(unsigned int) * 4) return false;
		unsigned int OldCount = *(unsigned int*)Mat.KeySpace;
		const unsigned int Base2 = sizeof(unsigned int) * 4;

		auto HasName = [&](const char* Nm2) -> bool {
			unsigned int Cur2 = Base2;
			for (unsigned int e = 0; e < OldCount; e++) {
				if (Cur2 + sizeof(unsigned int) > Mat.Size) return false;
				unsigned int FS2 = *(unsigned int*)(Mat.KeySpace + Cur2);
				const char* NM2 = Mat.KeySpace + Cur2 + sizeof(unsigned int);
				if (FS2 == (unsigned int)strlen(Nm2) + 1 && strcmp(NM2, Nm2) == 0)
					return true;
				Cur2 += sizeof(unsigned int) + FS2 + sizeof(unsigned int);
			}
			return false;
		};

		unsigned int Missing = 0, AddBytes = 0;
		for (unsigned int mi = 0; mi < SvcKrsSymbolCount; mi++) {
			if (HasName(SvcKrsSymbolNames[mi])) continue;
			Missing++;
			AddBytes += sizeof(unsigned int) + (unsigned int)strlen(SvcKrsSymbolNames[mi]) + 1
				+ sizeof(unsigned int);
		}
		if (Missing == 0) return false;

		Element Big, UU;
		NewUIntElementFunction(EmptyElement, UU);
		GetUIntElement(UU) = Mat.Size + AddBytes;
		ResizeElementFunction(UU, Big);
		ReleaseElementFunction(EmptyElement, UU);
		memcpy_s(Big.KeySpace, (size_t)Mat.Size, Mat.KeySpace, (size_t)Mat.Size);

		char* Wr = Big.KeySpace + Mat.Size;
		for (unsigned int mi = 0; mi < SvcKrsSymbolCount; mi++) {
			if (HasName(SvcKrsSymbolNames[mi])) continue;
			unsigned int NS2 = (unsigned int)strlen(SvcKrsSymbolNames[mi]) + 1;
			*(unsigned int*)Wr = NS2; Wr += sizeof(unsigned int);
			memcpy_s(Wr, NS2, SvcKrsSymbolNames[mi], NS2); Wr += NS2;
			*(unsigned int*)Wr = MapType; Wr += sizeof(unsigned int);
		}
		*(unsigned int*)Big.KeySpace = OldCount + Missing;
		Mat &= Big;

		std::cout << "Service KRS symbol table appended: +" << Missing << " names." << std::endl;
		return true;
	}

	bool ServiceGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		using namespace ServiceIntentionalitySuperIndex;

		const std::string LibFolder = "..\\..\\KRS\\Service_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		(void)Domain;
		(void)Range;

		CreateDirectoryA("..\\..\\KRS\\Service_KRS", nullptr);

		Element U;
		NewUIntElementFunction(EmptyElement, U);

		// ===== 0. 服务方案知识化（Solution Archive）=====
		// 照内核启动解决方案的意向性结构，把 7 个服务脚本方案序列化为知识库
		// 对象组（档案 + 信息 + 图 + 四件套 + 参数字典 = 11 对象/方案），登记进
		// 本库超索引字典区间；档案对象固定占 ISIOffset+40.. 槽位段，
		// 其余对象自 ObjectEnd+1 起顺序分配（写入器跳过档案段）。
		// 知识化开关：Solution Archive 对象组生成已实现（结构照内核启动方案），
		// 但反序列化往返（节点丢失）与 83 对象挂载稳定性仍在修，默认关闭——
		// 开启后区间扩到方案对象段，加载侧经 SolutionArchiveRead* 优先读档案。
		constexpr bool EnableSolutionArchive = true;
		unsigned int LibEndSI = ISIOffset + ObjectEnd;
		if (EnableSolutionArchive) {
			const char* PlanNames[8] = {
				"ServiceInspireLoop", "ServicePing", "ServiceEcho", "ServiceDefault",
				"ServiceShutdown", "ServiceInspectQFlow", "ServiceInspectMachine",
				"SvcLoopPost" };
			// SvcLoopKey（164140）专属父任务海报——头槽 +0x100 避开
			// 档案带/路由表占用区。
			unsigned int ArchiveBase = ISIOffset + 40;
			unsigned int CursorSI = ISIOffset + ObjectEnd + 1;
			bool PlanOk = true;

			for (unsigned int midP = 0; midP < 8 && PlanOk; midP++) {
				Element SLM;
				bool Compiled = false;
				try {
					Element Address, FstreamElement, StringElement;
					NewFstreamFunction(EmptyElement, FstreamElement);
					NewStringFunction(EmptyElement, StringElement);

					std::string LanPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
						PlanNames[midP] + ".lan";
					GetStringElement(StringElement) = LanPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					std::string PiPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
						PlanNames[midP] + ".pi";
					GetStringElement(StringElement) = PiPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					ReleaseStringFunction(EmptyElement, StringElement);
					ReleaseFstreamFunction(EmptyElement, FstreamElement);
					SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, SLM);
					Compiled = true;
				}
				catch (...) {
					Compiled = false;
				}

				if (!Compiled) {
					std::cout << "  [archive] compile failed: " << PlanNames[midP] << std::endl;
				}
				if (Compiled) {
					Element Domain, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
					NewUIntElementFunction(EmptyElement, UU);
					GetUIntElement(UU) = 6;
					UIntNewElementOrderFunction(UU, Domain);
					ReleaseElementFunction(EmptyElement, UU);

					NewUIntElementFunction(EmptyElement, ISIOff);
					NewUIntElementFunction(EmptyElement, ArcSI);
					NewUIntElementFunction(EmptyElement, CurSI);
					GetUIntElement(ISIOff) = ISIOffset;
					GetUIntElement(ArcSI) = midP < 7 ? ArchiveBase + midP : ISIOffset + 0x100;
					GetUIntElement(CurSI) = CursorSI;

					GetEleOrder(Domain, 0) |= ISIOff;
					GetEleOrder(Domain, 1) |= ArcSI;
					GetEleOrder(Domain, 2) |= CurSI;
					GetEleOrder(Domain, 3) |= SLM;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int NameLen = (unsigned int)strlen(PlanNames[midP]) + 1;
						GetUIntElement(NU) = NameLen;
						ResizeElementFunction(NU, NameStream);
						memcpy_s(NameStream.KeySpace, NameLen, PlanNames[midP], NameLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain, 4) |= NameStream;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int FolderLen = (unsigned int)LibFolder.size() + 1;
						GetUIntElement(NU) = FolderLen;
						ResizeElementFunction(NU, FolderEl);
						memcpy_s(FolderEl.KeySpace, FolderLen, LibFolder.c_str(), FolderLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain, 5) |= FolderEl;

					NewBoolElementFunction(EmptyElement, BoolOut);
					SolutionArchiveWriteObjectsFunction(Domain, BoolOut);
					PlanOk = GetBoolElement(BoolOut);
					if (!PlanOk) {
						std::cout << "  [archive] write failed: " << PlanNames[midP]
							<< " cursor=" << CursorSI << std::endl;
					}
					CursorSI = GetUIntElement(CurSI);
					if (PlanOk) LibEndSI = CursorSI - 1;
					if (PlanOk && ISIOffset + 0x100 > LibEndSI) LibEndSI = ISIOffset + 0x100;

					ReleaseElementFunction(EmptyElement, BoolOut);
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 3));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 4));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 5));
					ReleaseElementFunction(EmptyElement, Domain);
					ReleaseElementFunction(EmptyElement, ISIOff);
					ReleaseElementFunction(EmptyElement, ArcSI);
					ReleaseElementFunction(EmptyElement, CurSI);
					ReleaseElementFunction(EmptyElement, NameStream);
					ReleaseElementFunction(EmptyElement, FolderEl);
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}

			if (!PlanOk) {
				std::cout << "Service solution archive generation failed." << std::endl;
			}
		}

		if (EnableSolutionArchive) {
			std::cout << "  [archive] LibEndSI=" << LibEndSI << std::endl;
		}

		// ===== 0.5 服务路由表对象 524335（档案带末槽 ISIOffset+47）=====
		// CannedData = [u32 N][{u32 名长(含NUL)}{op名}{u32 档案SI}{u32 标志}]×N；
		// 标志 bit0=写类 op。新增 op = 追加一条目即可，服务主循环不再改。
		{
			const struct { const char* Op; unsigned int Archive; unsigned int Flags; }
				Routes[] = {
				{ "service.ping",             ISIOffset + 41, 0 },
				{ "service.echo",             ISIOffset + 42, 0 },
				{ "service.shutdown",         ISIOffset + 44, 0 },
				{ "service.inspect.qflow",    ISIOffset + 45, 0 },
				{ "service.inspect.machine",  ISIOffset + 46, 0 },
				{ "ws.echo",                  0xA0000 + 40, 0 },
				{ "ws.dbgdemo",               0xA0000 + 43, 0 },
				{ "ws.dbgsolo",               0xA0000 + 44, 0 },
				{ "assist.echo",              0xB0000 + 40, 1 },
				{ "assist.register",          0xB0000 + 41, 1 },
				{ "assist.unregister",        0xB0000 + 42, 1 },
				{ "assist.post",              0xB0000 + 44, 1 },
				{ "service.post",             ISIOffset + 119, 1 },
				{ "workshop.post",            0xA0000 + 63, 1 },
				{ "assist.task",              0xB0000 + 45, 1 },
				{ "service.task",             ISIOffset + 41, 1 },
				{ "workshop.task",            0xA0000 + 40, 1 },
				{ "filter.attach",            0x250000 + 45, 1 },
				// +46（2424878）为废弃槽：旧 UIntToSuperIndex 间接绑定坏档，
				// 勿再指回；修正档在 +48（2424880）。
				{ "filter.select",            0x250000 + 48, 1 },
				{ "epi.contract.fallback",    0x220000 + 42, 1 },
				{ "math.attach",              0x2A0000 + 318, 1 },
			};
			constexpr unsigned int RouteN =
				sizeof(Routes) / sizeof(Routes[0]);
			unsigned int StreamLength = sizeof(unsigned int);
			for (unsigned int midI = 0; midI < RouteN; midI++) {
				StreamLength += sizeof(unsigned int) * 3 +
					(unsigned int)strlen(Routes[midI].Op) + 1;
			}
			GetUIntElement(U) = StreamLength;
			Element Mat;
			ResizeElementFunction(U, Mat);
			char* Cur = Mat.KeySpace;
			*(unsigned int*)Cur = RouteN; Cur += sizeof(unsigned int);
			for (unsigned int midI = 0; midI < RouteN; midI++) {
				unsigned int NL = (unsigned int)strlen(Routes[midI].Op) + 1;
				*(unsigned int*)Cur = NL;              Cur += 4;
				memcpy_s(Cur, NL, Routes[midI].Op, NL); Cur += NL;
				*(unsigned int*)Cur = Routes[midI].Archive; Cur += 4;
				*(unsigned int*)Cur = Routes[midI].Flags;   Cur += 4;
			}

			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);
			ObjectAddPair(Obj, Quality, Mat);
			ReleaseElementFunction(EmptyElement, Quality);

			Element Name;
			MakeGBKStream(L"服务知识库操作路由表", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524335.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// ===== 1. 库内六个对象 =====
		// 524288 ISIMI：CannedData = [页数=1][{size,SI(首页)}]
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element FirstPageSI;
			MakeSI(ISIOffset + One_SuperIndex, FirstPageSI);
			GetUIntElement(U) = sizeof(unsigned int) + sizeof(unsigned int) + FirstPageSI.Size;
			Element Mat;
			ResizeElementFunction(U, Mat);
			*(unsigned int*)Mat.KeySpace = 1;
			*(unsigned int*)(Mat.KeySpace + sizeof(unsigned int)) = FirstPageSI.Size;
			memcpy_s(Mat.KeySpace + sizeof(unsigned int) * 2, FirstPageSI.Size,
				FirstPageSI.KeySpace, FirstPageSI.Size);
			ReleaseElementFunction(EmptyElement, FirstPageSI);
			ObjectAddPair(Obj, Quality, Mat);

			Element Name;
			MakeGBKStream(L"服务知识库管理者", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524288.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 524289 第一存储页：CannedData = EmptyOrder [count=1][页SI][{524288,524293}]
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element PageSI, BeginSI, EndSI;
			MakeSI(ISIOffset + One_SuperIndex, PageSI);
			MakeSI(ISIOffset + ObjectBegin, BeginSI);
			MakeSI(LibEndSI, EndSI);
			GetUIntElement(U) = sizeof(unsigned int) + (sizeof(unsigned int) + PageSI.Size) +
				(sizeof(unsigned int) + BeginSI.Size) * 2;
			Element Mat;
			ResizeElementFunction(U, Mat);
			char* Cur = Mat.KeySpace;
			*(unsigned int*)Cur = 1; Cur += 4;
			*(unsigned int*)Cur = PageSI.Size; Cur += 4;
			memcpy_s(Cur, PageSI.Size, PageSI.KeySpace, PageSI.Size); Cur += PageSI.Size;
			*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
			memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
			*(unsigned int*)Cur = EndSI.Size; Cur += 4;
			memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
			ReleaseElementFunction(EmptyElement, PageSI);
			ReleaseElementFunction(EmptyElement, BeginSI);
			ReleaseElementFunction(EmptyElement, EndSI);
			ObjectAddPair(Obj, Quality, Mat);

			Element Name;
			MakeGBKStream(L"服务知识库第一存储页", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524289.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 524290 包含信息：空对象
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			if (!WriteObjectFile(LibFolder + "524290.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 524291 SIID：CannedData = [区间数=1][{524288,524293}]
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element BeginSI, EndSI;
			MakeSI(ISIOffset + ObjectBegin, BeginSI);
			MakeSI(LibEndSI, EndSI);
			GetUIntElement(U) = sizeof(unsigned int) +
				(sizeof(unsigned int) + BeginSI.Size) * 2;
			Element Mat;
			ResizeElementFunction(U, Mat);
			char* Cur = Mat.KeySpace;
			*(unsigned int*)Cur = 1; Cur += 4;
			*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
			memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
			*(unsigned int*)Cur = EndSI.Size; Cur += 4;
			memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
			ReleaseElementFunction(EmptyElement, BeginSI);
			ReleaseElementFunction(EmptyElement, EndSI);
			ObjectAddPair(Obj, Quality, Mat);

			Element Name;
			MakeGBKStream(L"服务知识库意向性管理者字典", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524291.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 524292 基础信息实例：E_Belong_S → CoreKRSBaseInformation；
		//                    CoreKRSMapTable → 524293
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			Element BelongQ, BelongV;
			MakeSI(ISIOffset + E_Belong_S, BelongQ);
			MakeSI(ISIOffset + CoreKRSBaseInformation, BelongV);
			ObjectAddPair(Obj, BelongQ, BelongV);

			Element TableQ, TableV;
			MakeSI(ISIOffset + CoreKRSMapTable, TableQ);
			MakeSI(ISIOffset + MapTable, TableV);
			ObjectAddPair(Obj, TableQ, TableV);

			Element Name;
			MakeGBKStream(L"服务知识库基础信息", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524292.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, BelongQ);
			ReleaseElementFunction(EmptyElement, TableQ);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 524293 通用映射符号表实例：CannedData = DllElementManager 序列化流
		// [u32 项数]{[u32 符号名长][符号名(含NUL)][u32 类型码=Map_Type(2)]}×N
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);


			constexpr unsigned int EntryNumber = SvcKrsSymbolCount;
			constexpr unsigned int Map_Type = 2;

			unsigned int StreamLength = sizeof(unsigned int);
			for (unsigned int midI = 0; midI < EntryNumber; midI++) {
				StreamLength += sizeof(unsigned int) * 2 + (unsigned int)strlen(SvcKrsSymbolNames[midI]) + 1;
			}
			GetUIntElement(U) = StreamLength;
			Element Mat;
			ResizeElementFunction(U, Mat);

			*(unsigned int*)Mat.KeySpace = EntryNumber;
			char* Cur = Mat.KeySpace + sizeof(unsigned int);
			for (unsigned int midI = 0; midI < EntryNumber; midI++) {
				unsigned int NameSize = (unsigned int)strlen(SvcKrsSymbolNames[midI]) + 1;
				*(unsigned int*)Cur = NameSize; Cur += sizeof(unsigned int);
				memcpy_s(Cur, NameSize, SvcKrsSymbolNames[midI], NameSize); Cur += NameSize;
				*(unsigned int*)Cur = Map_Type; Cur += sizeof(unsigned int);
			}

			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);
			ObjectAddPair(Obj, Quality, Mat);
			ReleaseElementFunction(EmptyElement, Quality);

			Element Name;
			MakeGBKStream(L"服务知识库通用映射符号表", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "524293.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// ===== 2. 内核侧登记链对象 65623-65627 =====
		const unsigned int KQ_ShowStream = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		const unsigned int KQ_CannedData = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		const unsigned int KQ_StartInfo = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		const unsigned int KQ_DllInfo = IntentionalitySuperIndex::ISIOffset + 41;		// 65577
		const unsigned int KQ_Folder = IntentionalitySuperIndex::ISIOffset + 53;		// 65589
		const unsigned int KQ_Relative = IntentionalitySuperIndex::ISIOffset + 54;	// 65590

		const unsigned int EntrySI = 65623;
		const unsigned int StartInfoSI = 65624;
		const unsigned int DllSI = 65625;
		const unsigned int FolderSI = 65626;
		const unsigned int RelativeSI = 65627;

		// 幂等探测：65558 字典已含登记项 65623 即视为内核侧已完整生成
		{
			Element Obj;
			if (!ReadObjectFile(KernelFolder + "65558.txt", Obj)) return false;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
				Element EntrySIEle;
				MakeSI(EntrySI, EntrySIEle);
				bool Registered = StreamContainsElement(Mat, EntrySIEle);
				if (Registered) {
					std::cout << "Service KRS already registered; kernel side skipped.\n";

					// 去重：登记表可能含历史重复追加（旧探测偏移 bug 所致）。
					// 帧区就地压实，每项只保留首次出现。
					{
						char* Src = Mat.KeySpace + sizeof(unsigned int) * 4;
						char* End = Mat.KeySpace + Mat.Size;
						char* WriteCur = Src;
						unsigned int Kept = 0;
						while (Src + sizeof(unsigned int) <= End) {
							unsigned int FS = *(unsigned int*)Src;
							if (Src + sizeof(unsigned int) + FS > End) break;
							bool Dup = false;
							char* P = Mat.KeySpace + sizeof(unsigned int) * 4;
							while (P < WriteCur) {
								unsigned int PS = *(unsigned int*)P;
								if (PS == FS && memcmp(P + 4, Src + 4, FS) == 0) {
									Dup = true; break;
								}
								P += sizeof(unsigned int) + PS;
							}
							if (!Dup) {
								if (WriteCur != Src) {
									memmove_s(WriteCur, End - WriteCur,
										Src, sizeof(unsigned int) + FS);
								}
								WriteCur += sizeof(unsigned int) + FS;
								Kept++;
							}
							Src += sizeof(unsigned int) + FS;
						}
						if (Kept != *(unsigned int*)Mat.KeySpace) {
							*(unsigned int*)Mat.KeySpace = Kept;
							GetUIntElement(U) = (unsigned int)(WriteCur - Mat.KeySpace);
							Element NewMat;
							ResizeElementFunction(U, NewMat);
							memcpy_s(NewMat.KeySpace, NewMat.Size,
								Mat.KeySpace, NewMat.Size);
							ObjectPutSlot(Obj, KQ_CannedData, NewMat);
							WriteObjectFile(KernelFolder + "65558.txt", Obj);
						}
					}
				}
					// 增量追加暂不启用：实测改写 65558.txt 会把字典写坏，
					// 内核装载直接 [GV] AV（8023 → 8586 字节）。
					// 新原语的落地方式改为「删表全量重建」——Names[] 里已有它，
					// 重建后的表自然带上。
				ReleaseElementFunction(EmptyElement, EntrySIEle);
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				if (Registered) {
					ReleaseElementFunction(EmptyElement, U);
					return true;
				}
			}
			else {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}
		}

		// 65623 入口：{ShowStream→名, 65557→启动信息SI}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"服务知识库", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_StartInfo, Q);
			MakeSI(StartInfoSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65623.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65624 启动信息：{ShowStream→名, 65577→DLL实例, 65589→文件夹实例, 65590→相对地址实例}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"服务知识库启动信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_DllInfo, Q);
			MakeSI(DllSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_Folder, Q);
			MakeSI(FolderSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_Relative, Q);
			MakeSI(RelativeSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65624.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65625 DLL 信息：{CannedData→DLL 绝对路径}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\x64\\Debug\\Service_Base.dll", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"服务知识库动态链接库地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65625.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65626 文件夹信息：{CannedData→绝对文件夹地址}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\KRS\\Service_KRS", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"服务知识库文件夹地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65626.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65627 相对地址信息：{CannedData→SIID 文件名}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("524291.txt", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"服务知识库相对地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65627.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// ===== 3. 内核 ISID(65539) / 首页(65537) 末区间尾扩展到 65627 =====
		// 守卫：仅当当前末元素解码 UInt < 65627 才就地覆盖；已 ≥65627 跳过。
		{
			const char* Names[2] = { "65539.txt", "65537.txt" };
			for (unsigned int midI = 0; midI < 2; midI++) {
				Element Obj;
				if (!ReadObjectFile(KernelFolder + Names[midI], Obj)) return false;

				Element Mat;
				ZeroElementFunction(EmptyElement, Mat);
				if (!ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					return false;
				}

				Element NewEndSI;
				MakeSI(65627, NewEndSI);

				char* Cur = Mat.KeySpace + sizeof(unsigned int);
				char* LastElem = Cur;
				while (Cur + sizeof(unsigned int) <= Mat.KeySpace + Mat.Size) {
					LastElem = Cur;
					Cur += sizeof(unsigned int) + *(unsigned int*)Cur;
				}
				if (LastElem == Mat.KeySpace + sizeof(unsigned int) ||
					NewEndSI.Size != *(unsigned int*)LastElem) {
					ReleaseElementFunction(EmptyElement, NewEndSI);
					ZeroElementFunction(EmptyElement, Mat);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					return false;
				}

				Element LastView;
				LastView.Size = *(unsigned int*)LastElem;
				LastView.KeySpace = LastElem + sizeof(unsigned int);
				Element LastUInt;
				NewUIntElementFunction(EmptyElement, LastUInt);
				SuperIndexToUIntFunction(LastView, LastUInt);
				ZeroElementFunction(EmptyElement, LastView);
				if (GetUIntElement(LastUInt) >= 65627) {
					ReleaseElementFunction(EmptyElement, LastUInt);
					ReleaseElementFunction(EmptyElement, NewEndSI);
					ZeroElementFunction(EmptyElement, Mat);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					continue;
				}
				ReleaseElementFunction(EmptyElement, LastUInt);

				memcpy_s(LastElem + sizeof(unsigned int), NewEndSI.Size,
					NewEndSI.KeySpace, NewEndSI.Size);
				ReleaseElementFunction(EmptyElement, NewEndSI);

				Element MatCopy;
				CopyElementFunction(Mat, MatCopy);
				ZeroElementFunction(EmptyElement, Mat);
				ObjectPutSlot(Obj, KQ_CannedData, MatCopy);
				if (!WriteObjectFile(KernelFolder + Names[midI], Obj)) return false;
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			}
		}

		// ===== 4. 内核字典 65558 CannedData 追加登记项 65623（最后一步）=====
		{
			Element Obj;
			if (!ReadObjectFile(KernelFolder + "65558.txt", Obj)) return false;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (!ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}

			Element EntrySIEle;
			MakeSI(EntrySI, EntrySIEle);

			unsigned int OldSize = Mat.Size;
			GetUIntElement(U) = OldSize + sizeof(unsigned int) + EntrySIEle.Size;
			Element NewMat;
			ResizeElementFunction(U, NewMat);
			memcpy_s(NewMat.KeySpace, NewMat.Size, Mat.KeySpace, OldSize);
			*(unsigned int*)NewMat.KeySpace = *(unsigned int*)Mat.KeySpace + 1;
			char* Cur = NewMat.KeySpace + OldSize;
			*(unsigned int*)Cur = EntrySIEle.Size; Cur += 4;
			memcpy_s(Cur, EntrySIEle.Size, EntrySIEle.KeySpace, EntrySIEle.Size);
			ReleaseElementFunction(EmptyElement, EntrySIEle);
			ZeroElementFunction(EmptyElement, Mat);

			ObjectPutSlot(Obj, KQ_CannedData, NewMat);
			if (!WriteObjectFile(KernelFolder + "65558.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	Map ServiceGenerateKRSData(&NullElementSet, &NullElementSet, ServiceGenerateKRSDataFunction);

	// ===== 辅助知识库（Assist_KRS, 0xB0000）数据对象生成 =====
	// 1) 4 个脚本方案重归档（档案槽固定 +40/+41/+42/+44——路由表引用）；
	// 2) 本库 ISID(720899)/首页(720897) 区间覆盖到 LibEndSI（旧区间漏
	//    0xB0015-0xB001C 伴随对象与 0xB0028 档案槽）；
	// 3) 内核侧登记链对象 65638-65641 + 字典 65558 追加登记项 + 内核
	//    ISID(65539)/首页(65537) 末区间尾扩展——使 LoadCoreKRSManagement
	//    挂载时 Assist 与其余库一并完成加载。纯脚本库无 DLL 信息槽。幂等。
	bool AssistGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		const std::string LibFolder = "..\\..\\KRS\\Assist_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		constexpr unsigned int AOffset = 0xB0000;
		(void)Domain; (void)Range;

		CreateDirectoryA("..\\..\\KRS\\Assist_KRS", nullptr);

		Element U;
		NewUIntElementFunction(EmptyElement, U);

		// ===== 0. Assist 方案重归档 =====
		{
			const struct { const char* Name; unsigned int Archive; }
				Plans[] = {
				{ "AssistEcho",       AOffset + 40 },
				{ "AssistRegister",   AOffset + 41 },
				{ "AssistUnregister", AOffset + 42 },
				{ "AssistTaskPost",   AOffset + 45 },
				{ "AssistPost",       AOffset + 44 },
				{ "AssistKBOp",       AOffset + 47 },
			};
			unsigned int CursorSI = AOffset + 48;	// 伴随对象区（预留带 +29..+47）
			unsigned int LibEndSI = AOffset + 0x7A;
			bool PlanOk = true;
			const unsigned int PlanN = sizeof(Plans) / sizeof(Plans[0]);

			for (unsigned int midP = 0; midP < PlanN && PlanOk; midP++) {
				Element SLM;
				bool Compiled = false;
				try {
					Element Address, FstreamElement, StringElement;
					NewFstreamFunction(EmptyElement, FstreamElement);
					NewStringFunction(EmptyElement, StringElement);

					std::string LanPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
						Plans[midP].Name + ".lan";
					GetStringElement(StringElement) = LanPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
					FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					std::string PiPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
						Plans[midP].Name + ".pi";
					GetStringElement(StringElement) = PiPath.c_str();
					StringToStreamFunction(StringElement, Address);
					OpenFstreamFunction(Address, FstreamElement);
					FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
					CloseFstreamFunction(EmptyElement, FstreamElement);
					ReleaseElementFunction(EmptyElement, Address);

					ReleaseStringFunction(EmptyElement, StringElement);
					ReleaseFstreamFunction(EmptyElement, FstreamElement);
					SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, SLM);
					Compiled = true;
				}
				catch (...) {
					Compiled = false;
				}

				if (!Compiled) {
					std::cout << "  [archive] compile failed: " << Plans[midP].Name << std::endl;
				}
				if (Compiled) {
					Element Domain2, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
					NewUIntElementFunction(EmptyElement, UU);
					GetUIntElement(UU) = 6;
					UIntNewElementOrderFunction(UU, Domain2);
					ReleaseElementFunction(EmptyElement, UU);

					NewUIntElementFunction(EmptyElement, ISIOff);
					NewUIntElementFunction(EmptyElement, ArcSI);
					NewUIntElementFunction(EmptyElement, CurSI);
					GetUIntElement(ISIOff) = AOffset;
					GetUIntElement(ArcSI) = Plans[midP].Archive;
					GetUIntElement(CurSI) = CursorSI;

					GetEleOrder(Domain2, 0) |= ISIOff;
					GetEleOrder(Domain2, 1) |= ArcSI;
					GetEleOrder(Domain2, 2) |= CurSI;
					GetEleOrder(Domain2, 3) |= SLM;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int NameLen = (unsigned int)strlen(Plans[midP].Name) + 1;
						GetUIntElement(NU) = NameLen;
						ResizeElementFunction(NU, NameStream);
						memcpy_s(NameStream.KeySpace, NameLen, Plans[midP].Name, NameLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain2, 4) |= NameStream;

					{
						Element NU;
						NewUIntElementFunction(EmptyElement, NU);
						unsigned int FolderLen = (unsigned int)LibFolder.size() + 1;
						GetUIntElement(NU) = FolderLen;
						ResizeElementFunction(NU, FolderEl);
						memcpy_s(FolderEl.KeySpace, FolderLen, LibFolder.c_str(), FolderLen);
						ReleaseElementFunction(EmptyElement, NU);
					}
					GetEleOrder(Domain2, 5) |= FolderEl;

					NewBoolElementFunction(EmptyElement, BoolOut);
					SolutionArchiveWriteObjectsFunction(Domain2, BoolOut);
					PlanOk = GetBoolElement(BoolOut);
					if (!PlanOk) {
						std::cout << "  [archive] write failed: " << Plans[midP].Name
							<< " cursor=" << CursorSI << std::endl;
					}
					CursorSI = GetUIntElement(CurSI);
					if (PlanOk && CursorSI - 1 > LibEndSI) LibEndSI = CursorSI - 1;

					ReleaseElementFunction(EmptyElement, BoolOut);
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain2, 3));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain2, 4));
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain2, 5));
					ReleaseElementFunction(EmptyElement, Domain2);
					ReleaseElementFunction(EmptyElement, ISIOff);
					ReleaseElementFunction(EmptyElement, ArcSI);
					ReleaseElementFunction(EmptyElement, CurSI);
					ReleaseElementFunction(EmptyElement, NameStream);
					ReleaseElementFunction(EmptyElement, FolderEl);
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
			if (!PlanOk) {
				std::cout << "Assist solution archive generation failed." << std::endl;
			}
			else {
				std::cout << "  [assist archive] LibEndSI=" << LibEndSI << std::endl;
			}

			// ===== 1. 修 Assist 首页(720897)/ISID(720899) 区间 → {0xB0000, LibEndSI} =====
			const unsigned int AQ_CannedData = AOffset + 2;
			{
				// 720897 首页 EmptyOrder：[u32 区间数=1][页SI][{begin,end}]
				Element Obj;
				if (ReadObjectFile(LibFolder + "720897.txt", Obj)) {
					Element PageSI, BeginSI, EndSI;
					MakeSI(AOffset + 1, PageSI);
					MakeSI(AOffset, BeginSI);
					MakeSI(LibEndSI, EndSI);
					GetUIntElement(U) = sizeof(unsigned int) + (sizeof(unsigned int) + PageSI.Size) +
						(sizeof(unsigned int) + BeginSI.Size) * 2;
					Element Mat;
					ResizeElementFunction(U, Mat);
					char* Cur = Mat.KeySpace;
					*(unsigned int*)Cur = 1; Cur += 4;
					*(unsigned int*)Cur = PageSI.Size; Cur += 4;
					memcpy_s(Cur, PageSI.Size, PageSI.KeySpace, PageSI.Size); Cur += PageSI.Size;
					*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
					memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
					*(unsigned int*)Cur = EndSI.Size; Cur += 4;
					memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
					ReleaseElementFunction(EmptyElement, PageSI);
					ReleaseElementFunction(EmptyElement, BeginSI);
					ReleaseElementFunction(EmptyElement, EndSI);
					ObjectPutSlot(Obj, AQ_CannedData, Mat);
					WriteObjectFile(LibFolder + "720897.txt", Obj);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				}

				// 720899 ISID：[u32 区间数=1][{begin,end}]
				Element Obj2;
				if (ReadObjectFile(LibFolder + "720899.txt", Obj2)) {
					Element BeginSI, EndSI;
					MakeSI(AOffset, BeginSI);
					MakeSI(LibEndSI, EndSI);
					GetUIntElement(U) = sizeof(unsigned int) +
						(sizeof(unsigned int) + BeginSI.Size) * 2;
					Element Mat;
					ResizeElementFunction(U, Mat);
					char* Cur = Mat.KeySpace;
					*(unsigned int*)Cur = 1; Cur += 4;
					*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
					memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
					*(unsigned int*)Cur = EndSI.Size; Cur += 4;
					memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
					ReleaseElementFunction(EmptyElement, BeginSI);
					ReleaseElementFunction(EmptyElement, EndSI);
					ObjectPutSlot(Obj2, AQ_CannedData, Mat);
					WriteObjectFile(LibFolder + "720899.txt", Obj2);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj2);
				}
			}
		}

		// ===== 2. 内核侧登记链对象 65638-65641（无 DLL 信息槽）=====
		const unsigned int KQ_ShowStream = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		const unsigned int KQ_CannedData = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		const unsigned int KQ_StartInfo = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		const unsigned int KQ_Folder = IntentionalitySuperIndex::ISIOffset + 53;		// 65589
		const unsigned int KQ_Relative = IntentionalitySuperIndex::ISIOffset + 54;	// 65590

		const unsigned int EntrySI = 65638;
		const unsigned int StartInfoSI = 65639;
		const unsigned int FolderSI = 65640;
		const unsigned int RelativeSI = 65641;

		// 幂等探测：65558 字典已含登记项 65638 即视为内核侧已完整生成
		{
			Element Obj;
			if (!ReadObjectFile(KernelFolder + "65558.txt", Obj)) return false;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
				Element EntrySIEle;
				MakeSI(EntrySI, EntrySIEle);
				bool Registered = StreamContainsElement(Mat, EntrySIEle);
				ReleaseElementFunction(EmptyElement, EntrySIEle);
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				if (Registered) {
					ReleaseElementFunction(EmptyElement, U);
					return true;
				}
			}
			else {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}
		}

		// 65638 入口：{ShowStream→名, 65557→启动信息SI}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"辅助知识库", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_StartInfo, Q);
			MakeSI(StartInfoSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65638.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65639 启动信息：{ShowStream→名, 65589→文件夹实例, 65590→相对地址实例}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"辅助知识库启动信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_Folder, Q);
			MakeSI(FolderSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_Relative, Q);
			MakeSI(RelativeSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65639.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65640 文件夹信息：{CannedData→绝对文件夹地址}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\KRS\\Assist_KRS", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"辅助知识库文件夹地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65640.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65641 相对地址信息：{CannedData→SIID 文件名}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("720899.txt", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"辅助知识库相对地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65641.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// ===== 3. 内核 ISID(65539) / 首页(65537) 末区间尾扩展到 65641 =====
		{
			const char* Names[2] = { "65539.txt", "65537.txt" };
			for (unsigned int midI = 0; midI < 2; midI++) {
				Element Obj;
				if (!ReadObjectFile(KernelFolder + Names[midI], Obj)) return false;

				Element Mat;
				ZeroElementFunction(EmptyElement, Mat);
				if (!ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					return false;
				}

				Element NewEndSI;
				MakeSI(65641, NewEndSI);

				char* Cur = Mat.KeySpace + sizeof(unsigned int);
				char* LastElem = Cur;
				while (Cur + sizeof(unsigned int) <= Mat.KeySpace + Mat.Size) {
					LastElem = Cur;
					Cur += sizeof(unsigned int) + *(unsigned int*)Cur;
				}
				if (LastElem == Mat.KeySpace + sizeof(unsigned int) ||
					NewEndSI.Size != *(unsigned int*)LastElem) {
					ReleaseElementFunction(EmptyElement, NewEndSI);
					ZeroElementFunction(EmptyElement, Mat);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					return false;
				}

				Element LastView;
				LastView.Size = *(unsigned int*)LastElem;
				LastView.KeySpace = LastElem + sizeof(unsigned int);
				Element LastUInt;
				NewUIntElementFunction(EmptyElement, LastUInt);
				SuperIndexToUIntFunction(LastView, LastUInt);
				ZeroElementFunction(EmptyElement, LastView);
				if (GetUIntElement(LastUInt) >= 65641) {
					ReleaseElementFunction(EmptyElement, LastUInt);
					ReleaseElementFunction(EmptyElement, NewEndSI);
					ZeroElementFunction(EmptyElement, Mat);
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					continue;
				}
				ReleaseElementFunction(EmptyElement, LastUInt);

				memcpy_s(LastElem + sizeof(unsigned int), NewEndSI.Size,
					NewEndSI.KeySpace, NewEndSI.Size);
				ReleaseElementFunction(EmptyElement, NewEndSI);

				Element MatCopy;
				CopyElementFunction(Mat, MatCopy);
				ZeroElementFunction(EmptyElement, Mat);
				ObjectPutSlot(Obj, KQ_CannedData, MatCopy);
				if (!WriteObjectFile(KernelFolder + Names[midI], Obj)) return false;
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			}
		}

		// ===== 4. 内核字典 65558 CannedData 追加登记项 65638（最后一步）=====
		{
			Element Obj;
			if (!ReadObjectFile(KernelFolder + "65558.txt", Obj)) return false;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (!ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}

			Element EntrySIEle;
			MakeSI(EntrySI, EntrySIEle);

			unsigned int OldSize = Mat.Size;
			GetUIntElement(U) = OldSize + sizeof(unsigned int) + EntrySIEle.Size;
			Element NewMat;
			ResizeElementFunction(U, NewMat);
			memcpy_s(NewMat.KeySpace, NewMat.Size, Mat.KeySpace, OldSize);
			*(unsigned int*)NewMat.KeySpace = *(unsigned int*)Mat.KeySpace + 1;
			char* Cur = NewMat.KeySpace + OldSize;
			*(unsigned int*)Cur = EntrySIEle.Size; Cur += 4;
			memcpy_s(Cur, EntrySIEle.Size, EntrySIEle.KeySpace, EntrySIEle.Size);
			ReleaseElementFunction(EmptyElement, EntrySIEle);
			ZeroElementFunction(EmptyElement, Mat);

			ObjectPutSlot(Obj, KQ_CannedData, NewMat);
			if (!WriteObjectFile(KernelFolder + "65558.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	Map AssistGenerateKRSData(&NullElementSet, &NullElementSet, AssistGenerateKRSDataFunction);
}
