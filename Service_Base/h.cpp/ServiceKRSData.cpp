#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

#include"Language/h.cpp/All_Language.h"

#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<fstream>

namespace Q_A {
	namespace {
		using namespace ServiceIntentionalitySuperIndex;

		// ===== 元素构造小助手 =====
		void MakeSI(unsigned int Value, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Value;
			UIntToSuperIndexFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
		}

		void MakeStream(const char* Text, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)strlen(Text) + 1;
			ResizeElementFunction(U, Out);
			memcpy_s(Out.KeySpace, Out.Size, Text, Out.Size);
			ReleaseElementFunction(EmptyElement, U);
		}

		// UTF-16 文本 → GBK(代码页936) 名流（含 NUL 结尾）。
		void MakeGBKStream(const wchar_t* Text, Element& Out)
		{
			constexpr unsigned int GBKCodePage = 936;
			int Len = WideCharToMultiByte(GBKCodePage, 0, Text, -1, nullptr, 0, nullptr, nullptr);
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)Len;
			ResizeElementFunction(U, Out);
			WideCharToMultiByte(GBKCodePage, 0, Text, -1, Out.KeySpace, Len, nullptr, nullptr);
			ReleaseElementFunction(EmptyElement, U);
		}

		// 对象加序偶：Add 质性槽 → Select 位序 → Put 质料（质料所有权移交）。
		void ObjectAddPair(Element& Object, Element& Quality, Element& Material)
		{
			AddIntentionalityObjectFunction(Quality, Object);

			Element Pair;
			NewOrderedPairFunction(EmptyElement, Pair);
			Element Idx;
			NewUIntElementFunction(EmptyElement, Idx);

			GetEleOrder(Pair, 0) |= Quality;
			GetEleOrder(Pair, 1) |= Object;
			SelectIntentionalityObjectFunction(Pair, Idx);

			GetEleOrder(Pair, 0) |= Idx;
			GetEleOrder(Pair, 1) &= Material;
			PutIntentionalityObjectFunction(Pair, Object);

			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, Idx);
		}

		bool WriteObjectFile(const std::string& Path, Element& Object)
		{
			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);

			std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
			FS.open(Path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
			if (!FS.is_open()) {
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			FstreamWriteIntentionalityObjectFunction(Object, Fstream);
			FS.close();
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return true;
		}

		bool ReadObjectFile(const std::string& Path, Element& Object)
		{
			Element Address;
			Address.Size = (unsigned int)Path.size() + 1;
			Address.KeySpace = (char*)Path.c_str();

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			if (!OpenFstreamFunction(Address, Fstream)) {
				ZeroElementFunction(EmptyElement, Address);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			ZeroElementFunction(EmptyElement, Address);
			try {
				FstreamReadIntentionalityObjectFunction(Fstream, Object);
			}
			catch (Element&) {
				CloseFstreamFunction(EmptyElement, Fstream);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return true;
		}

		// 取对象指定质性槽的质料（读视图，调用方 Zero）。
		bool ObjectReadSlot(Element& Object, unsigned int QualityUInt, Element& Material)
		{
			Element Quality;
			MakeSI(QualityUInt, Quality);
			Element Pair;
			NewOrderedPairFunction(EmptyElement, Pair);
			Element Idx;
			NewUIntElementFunction(EmptyElement, Idx);

			GetEleOrder(Pair, 0) |= Quality;
			GetEleOrder(Pair, 1) |= Object;
			SelectIntentionalityObjectFunction(Pair, Idx);
			bool Found = GetUIntElement(Idx) != UINT_MAX;
			if (Found) {
				GetEleOrder(Pair, 0) |= Idx;
				GetEleOrder(Pair, 1) |= Object;
				ReadIntentionalityObjectFunction(Pair, Material);
			}
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, Idx);
			ReleaseElementFunction(EmptyElement, Quality);
			return Found;
		}

		// 对象指定质性槽覆盖写质料（无则 Add，有则 Release 旧值再 Put）。
		void ObjectPutSlot(Element& Object, unsigned int QualityUInt, Element& Material)
		{
			Element Quality;
			MakeSI(QualityUInt, Quality);
			Element Pair;
			NewOrderedPairFunction(EmptyElement, Pair);
			Element Idx;
			NewUIntElementFunction(EmptyElement, Idx);

			GetEleOrder(Pair, 0) |= Quality;
			GetEleOrder(Pair, 1) |= Object;
			SelectIntentionalityObjectFunction(Pair, Idx);
			if (GetUIntElement(Idx) == UINT_MAX) {
				ObjectAddPair(Object, Quality, Material);
			}
			else {
				GetEleOrder(Pair, 0) |= Idx;
				Element Old;
				GetEleOrder(Pair, 1) |= Object;
				GetIntentionalityObjectFunction(Pair, Old);
				ReleaseElementFunction(EmptyElement, Old);
				GetEleOrder(Pair, 0) |= Idx;
				GetEleOrder(Pair, 1) &= Material;
				PutIntentionalityObjectFunction(Pair, Object);
			}
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, Idx);
			ReleaseElementFunction(EmptyElement, Quality);
		}

		// 在 [u32 count][{u32 size}{bytes}×N] 元素帧流中查找目标元素（字节相等）。
		bool StreamContainsElement(Element& Stream, Element& Target)
		{
			char* Cur = Stream.KeySpace + sizeof(unsigned int) * 4;
			char* End = Stream.KeySpace + Stream.Size;
			while (Cur + sizeof(unsigned int) <= End) {
				unsigned int S = *(unsigned int*)Cur;
				if (Cur + sizeof(unsigned int) + S > End) {
					break;
				}
				if (S == Target.Size &&
					memcmp(Cur + sizeof(unsigned int), Target.KeySpace, S) == 0) {
					return true;
				}
				Cur += sizeof(unsigned int) + S;
			}
			return false;
		}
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
			const char* PlanNames[7] = {
				"ServiceInspireLoop", "ServicePing", "ServiceEcho", "ServiceDefault",
				"ServiceShutdown", "ServiceInspectQFlow", "ServiceInspectMachine" };
			unsigned int ArchiveBase = ISIOffset + 40;
			unsigned int CursorSI = ISIOffset + ObjectEnd + 1;
			bool PlanOk = true;

			for (unsigned int midP = 0; midP < 7 && PlanOk; midP++) {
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
					GetUIntElement(ArcSI) = ArchiveBase + midP;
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

			const char* Names[] = {
				"ServicePack",
				"ServiceEncode",
				"ServiceDecode",
				"ServiceRequestNext",
				"ServiceRespond",
				"ServiceField",
				"ServiceOrderItem",
				"ServiceFieldEq",
				"ServiceResponseMake",
				"ServiceOr",
				"ServiceNot",
				"ServiceAnd",
				"ServiceKBaseList",
				"ServiceKBaseObjects",
				"ServiceInspectContexts",
				"ServiceInspectQFlow",
				"ServiceInspectMachine",
			};
			constexpr unsigned int EntryNumber = sizeof(Names) / sizeof(Names[0]);
			constexpr unsigned int Map_Type = 2;

			unsigned int StreamLength = sizeof(unsigned int);
			for (unsigned int midI = 0; midI < EntryNumber; midI++) {
				StreamLength += sizeof(unsigned int) * 2 + (unsigned int)strlen(Names[midI]) + 1;
			}
			GetUIntElement(U) = StreamLength;
			Element Mat;
			ResizeElementFunction(U, Mat);

			*(unsigned int*)Mat.KeySpace = EntryNumber;
			char* Cur = Mat.KeySpace + sizeof(unsigned int);
			for (unsigned int midI = 0; midI < EntryNumber; midI++) {
				unsigned int NameSize = (unsigned int)strlen(Names[midI]) + 1;
				*(unsigned int*)Cur = NameSize; Cur += sizeof(unsigned int);
				memcpy_s(Cur, NameSize, Names[midI], NameSize); Cur += NameSize;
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
			MakeStream("D:\\AGI\\Q_A\\AI0001\\Q_A\\x64\\Debug\\Service_Base.dll", V);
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
			MakeStream("D:\\AGI\\Q_A\\AI0001\\Q_A\\KRS\\Service_KRS", V);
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
}
