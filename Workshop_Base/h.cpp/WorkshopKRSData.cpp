#include"Workshop.h"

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
		using namespace WorkshopIntentionalitySuperIndex;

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
		// （CP936 宏已从新 SDK 移除，用字面量 936。）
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

		// 在 [u32 count][12B 保留头][{u32 size}{bytes}×N] 元素帧流中查找目标元素
		// （字节相等）。登记表帧区起始偏移=16（对齐 BootstrapKRSLoadTest）。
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

	bool WorkshopGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		using namespace WorkshopIntentionalitySuperIndex;

		const std::string LibFolder = "..\\..\\KRS\\Workshop_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		(void)Domain;
		(void)Range;

		Element U;
		NewUIntElementFunction(EmptyElement, U);

		// ===== 0. 工作坊方案知识化（Solution Archive）=====
		// 严厉要求：本库脚本语言方案一律知识化归档为库内意向性对象、接受
		// 超索引字典（ISID）统一管理，禁止脱离字典以散文件直编译运行。
		// 布局：档案槽 ISIOffset+40..+47；伴随对象自 ISIOffset+48 起
		// （+6..+9、+10..+39 预留方案目录/描述单元扩展区，照计划案 §3.2）。
		unsigned int LibEndSI = ISIOffset + ObjectEnd;
		{
			const char* PlanName = "WorkshopEcho";
			unsigned int ArchiveSI = ISIOffset + 40;
			unsigned int CursorSI = ISIOffset + 48;

			Element SLM;
			bool Compiled = false;
			try {
				Element Address, FstreamElement, StringElement;
				NewFstreamFunction(EmptyElement, FstreamElement);
				NewStringFunction(EmptyElement, StringElement);

				std::string LanPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
					PlanName + ".lan";
				GetStringElement(StringElement) = LanPath.c_str();
				StringToStreamFunction(StringElement, Address);
				OpenFstreamFunction(Address, FstreamElement);
				NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
				CloseFstreamFunction(EmptyElement, FstreamElement);
				ReleaseElementFunction(EmptyElement, Address);

				std::string PiPath = std::string("..\\..\\KRS\\Data\\KRS_Solution\\") +
					PlanName + ".pi";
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
				std::cout << "  [archive] compile failed: " << PlanName << std::endl;
			}
			else {
				Element Domain2, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
				NewUIntElementFunction(EmptyElement, UU);
				GetUIntElement(UU) = 6;
				UIntNewElementOrderFunction(UU, Domain2);
				ReleaseElementFunction(EmptyElement, UU);

				NewUIntElementFunction(EmptyElement, ISIOff);
				NewUIntElementFunction(EmptyElement, ArcSI);
				NewUIntElementFunction(EmptyElement, CurSI);
				GetUIntElement(ISIOff) = ISIOffset;
				GetUIntElement(ArcSI) = ArchiveSI;
				GetUIntElement(CurSI) = CursorSI;

				GetEleOrder(Domain2, 0) |= ISIOff;
				GetEleOrder(Domain2, 1) |= ArcSI;
				GetEleOrder(Domain2, 2) |= CurSI;
				GetEleOrder(Domain2, 3) |= SLM;

				{
					Element NU;
					NewUIntElementFunction(EmptyElement, NU);
					unsigned int NameLen = (unsigned int)strlen(PlanName) + 1;
					GetUIntElement(NU) = NameLen;
					ResizeElementFunction(NU, NameStream);
					memcpy_s(NameStream.KeySpace, NameLen, PlanName, NameLen);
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
				if (!GetBoolElement(BoolOut)) {
					std::cout << "  [archive] write failed: " << PlanName
						<< " cursor=" << CursorSI << std::endl;
				}
				CursorSI = GetUIntElement(CurSI);
				if (GetBoolElement(BoolOut)) LibEndSI = CursorSI - 1;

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
			if (Compiled) {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
			std::cout << "  [archive] LibEndSI=" << LibEndSI << std::endl;
		}

		// ===== 1. 库内六个对象 =====
		// 655360 ISIMI：CannedData = [页数=1][{size,SI(首页)}]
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
			MakeGBKStream(L"工作坊知识库管理者", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "655360.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 655361 第一存储页：CannedData = EmptyOrder [count=1][页SI][{655360,LibEndSI}]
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
			MakeGBKStream(L"工作坊知识库第一存储页", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "655361.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 655362 包含信息：空对象
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			if (!WriteObjectFile(LibFolder + "655362.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 655363 SIID：CannedData = [区间数=1][{655360,LibEndSI}]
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
			MakeGBKStream(L"工作坊知识库意向性管理者字典", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "655363.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 655364 基础信息实例：E_Belong_S → CoreKRSBaseInformation；
		//                    CoreKRSMapTable → 655365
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
			MakeGBKStream(L"工作坊知识库基础信息", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "655364.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, BelongQ);
			ReleaseElementFunction(EmptyElement, TableQ);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 655365 通用映射符号表实例：CannedData = DllElementManager 序列化流
		// [u32 项数]{[u32 符号名长][符号名(含NUL)][u32 类型码=Map_Type(2)]}×N
		// ——与 CoreKRSLoadElementTable/DataToDllElementManager 消费约定一致。
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			const char* Names[] = {
				"WorkshopVersion",
				"WorkshopGuard",
				"WorkshopObjectLogin",
				"WorkshopObjectPut",
				"WorkshopObjectLogout",
				"WorkshopPersist",
				"WorkshopISMDrop",
				"WorkshopSolutionCompile",
				"WorkshopSolutionArchive",
				"WorkshopRouteRegister",
				"WorkshopKRSCreate",
				"WorkshopDebugOutput",
				"WorkshopDebugTail",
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
			MakeGBKStream(L"工作坊知识库通用映射符号表", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "655365.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// ===== 2. 内核侧登记链对象 65633-65637 =====
		const unsigned int KQ_ShowStream = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		const unsigned int KQ_CannedData = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		const unsigned int KQ_StartInfo = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		const unsigned int KQ_DllInfo = IntentionalitySuperIndex::ISIOffset + 41;		// 65577
		const unsigned int KQ_Folder = IntentionalitySuperIndex::ISIOffset + 53;		// 65589
		const unsigned int KQ_Relative = IntentionalitySuperIndex::ISIOffset + 54;	// 65590

		const unsigned int EntrySI = 65633;
		const unsigned int StartInfoSI = 65634;
		const unsigned int DllSI = 65635;
		const unsigned int FolderSI = 65636;
		const unsigned int RelativeSI = 65637;

		// 幂等探测：65558 字典已含登记项 65633 即视为内核侧已完整生成
		// （65558 追加排在最后，它缺失则此前一切产物一律重建）。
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
					std::cout << "Workshop KRS already registered; kernel side skipped.\n";
					ReleaseElementFunction(EmptyElement, U);
					return true;
				}
			}
			else {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}
		}

		// 65633 入口：{ShowStream→名, 65557→启动信息SI}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"工作坊知识库", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_StartInfo, Q);
			MakeSI(StartInfoSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65633.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65634 启动信息：{ShowStream→名, 65577→DLL实例, 65589→文件夹实例, 65590→相对地址实例}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"工作坊知识库启动信息", V);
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
			if (!WriteObjectFile(KernelFolder + "65634.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65635 DLL 信息：{CannedData→DLL 仓库根相对路径}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\x64\\Debug\\Workshop_Base.dll", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"工作坊知识库动态链接库地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65635.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65636 文件夹信息：{CannedData→绝对文件夹地址}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\KRS\\Workshop_KRS", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"工作坊知识库文件夹地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65636.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 65637 相对地址信息：{CannedData→SIID 文件名}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("655363.txt", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"工作坊知识库相对地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "65637.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// ===== 3. 内核 ISID(65539) / 首页(65537) 末区间尾扩展到 65637 =====
		// 守卫：仅当当前末元素解码 UInt < 65637 才就地覆盖；已 ≥65637 则跳过
		// （不覆盖更后的登记，防止其他插件扩展后再跑本生成器导致区间回缩）。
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
				MakeSI(65637, NewEndSI);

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

				// 解码当前末元素：已是 65637 或更后则本文件无需改动。
				Element LastView;
				LastView.Size = *(unsigned int*)LastElem;
				LastView.KeySpace = LastElem + sizeof(unsigned int);
				Element LastUInt;
				NewUIntElementFunction(EmptyElement, LastUInt);
				SuperIndexToUIntFunction(LastView, LastUInt);
				ZeroElementFunction(EmptyElement, LastView);
				if (GetUIntElement(LastUInt) >= 65637) {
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

		// ===== 4. 内核字典 65558 CannedData 追加登记项 65633（最后一步）=====
		// 排在最后：探测到 65558 已含登记项 = 此前各步均已成功完成。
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

			// 【v2 格式守卫】65558 的 CannedData 已迁为 v2 字典流：
			//   [u32 count|0x80000000][u32 页][u32 扩][u32 留]
			//   + 逐项 [u32 SI长][SI][u32 记录长][KRIR 记录]
			// 本函数下面那段是 **v0** 写法（count+1 后只追加 SI，无 KRIR 记录、
			// 不动 0x80000000 版本位）。若对 v2 流照此追加，会把版本位清掉、
			// 把页/扩/留三元组当成第一个 SI 项，整表错位且新项无法被消费侧遍历到
			// （表现为「文件写得进去、kbase.list 看不见」）。
			// 故检测到 v2 前缀即明确拒绝：宁可失败也不写坏字典。
			if (Mat.KeySpace != nullptr && Mat.Size >= sizeof(unsigned int) &&
				(*(unsigned int*)Mat.KeySpace & 0x80000000u) != 0) {
				std::cout << "65558 already migrated to v2 KRIR dictionary; "
					"refusing v0 append (entry " << EntrySI << ").\n";
				ReleaseElementFunction(EmptyElement, EntrySIEle);
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}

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
}
