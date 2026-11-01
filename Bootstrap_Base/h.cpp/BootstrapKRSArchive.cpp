#include"BootstrapKRSArchive.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"
#include"BootstrapIntentionalitySuperIndex.h"
#include"Language/h.cpp/All_Language.h"
#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<fstream>

namespace Q_A {
	namespace {
		using namespace BootstrapIntentionalitySuperIndex;

		// ===== 元素构造小助手（与 ServiceKRSData 同构） =====
		void MakeSI(unsigned int Value, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Value;
			UIntToSuperIndexFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
		}

		void MakeByteStream(const char* Text, unsigned int Len, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Len;
			ResizeElementFunction(U, Out);
			memcpy_s(Out.KeySpace, Out.Size, Text, Out.Size);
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

		// 编译一个方案脚本为 SLM（.lan 图 + .pi 参数 + 登录/登出字典构建）。
		bool CompilePlanSLM(const char* LanPath, const char* PiPath, Element& SLM)
		{
			Element Address, FstreamElement, StringElement;
			NewFstreamFunction(EmptyElement, FstreamElement);
			NewStringFunction(EmptyElement, StringElement);

			bool Ok = false;
			try {
				GetStringElement(StringElement) = LanPath;
				StringToStreamFunction(StringElement, Address);
				OpenFstreamFunction(Address, FstreamElement);
				NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
				CloseFstreamFunction(EmptyElement, FstreamElement);
				ReleaseElementFunction(EmptyElement, Address);

				GetStringElement(StringElement) = PiPath;
				StringToStreamFunction(StringElement, Address);
				OpenFstreamFunction(Address, FstreamElement);
				FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
				CloseFstreamFunction(EmptyElement, FstreamElement);
				ReleaseElementFunction(EmptyElement, Address);
				Ok = true;
			}
			catch (...) {
				Ok = false;
			}
			ReleaseStringFunction(EmptyElement, StringElement);
			ReleaseFstreamFunction(EmptyElement, FstreamElement);
			if (Ok) {
				SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(
					EmptyElement, SLM);
			}
			return Ok;
		}

		// 重写 SIID/页对象的区间质料：[2]{Begin,End}{高区保留,高区保留}。
		// 区间2 = BootstrapInspireSolution(0x28100) 质性对象单点段，保持不变。
		bool RewriteRangeObject(const std::string& LibFolder, unsigned int ObjectSI,
			unsigned int EndSIValue, unsigned int ItemSI)
		{
			Element Object;
			NewIntentionalityObjectFunction(EmptyElement, Object);
			std::string Path = LibFolder + std::to_string(ObjectSI) + ".txt";
			if (!ReadObjectFile(Path, Object)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Object);
				return false;
			}

			// SIID stream (ItemSI==0):  [count=2][{Begin,End}{Hi,Hi}]
			// Page EmptyOrder (ItemSI): [count=2][ItemSI][{Begin,End}{Hi,Hi}]
			// Hi = BootstrapInspireSolution(0x28100) single-point range, kept.
			Element BeginSI, EndSI, HiSI, IndSI;
			MakeSI(ISIOffset, BeginSI);
			MakeSI(EndSIValue, EndSI);
			MakeSI(ISIOffset + BootstrapInspireSolution, HiSI);
			if (ItemSI != 0) {
				MakeSI(ItemSI, IndSI);
			}

			unsigned int Total = sizeof(unsigned int) +
				(sizeof(unsigned int) + BeginSI.Size) * 2 +
				(sizeof(unsigned int) + HiSI.Size) * 2 +
				(ItemSI != 0 ? sizeof(unsigned int) + IndSI.Size : 0);
			Element Mat;
			{
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = Total;
				ResizeElementFunction(U, Mat);
				ReleaseElementFunction(EmptyElement, U);
			}
			char* Cur = Mat.KeySpace;
			*(unsigned int*)Cur = 2; Cur += 4;
			auto PutElem = [&](Element& E) {
				*(unsigned int*)Cur = E.Size; Cur += 4;
				memcpy_s(Cur, E.Size, E.KeySpace, E.Size); Cur += E.Size;
			};
			if (ItemSI != 0) {
				PutElem(IndSI);
			}
			PutElem(BeginSI); PutElem(EndSI);
			PutElem(HiSI); PutElem(HiSI);
			ReleaseElementFunction(EmptyElement, BeginSI);
			ReleaseElementFunction(EmptyElement, EndSI);
			ReleaseElementFunction(EmptyElement, HiSI);
			if (ItemSI != 0) {
				ReleaseElementFunction(EmptyElement, IndSI);
			}

			ObjectPutSlot(Object, ISIOffset + CannedData, Mat);
			bool Ok = WriteObjectFile(Path, Object);
			ReleaseIntentionalityObjectFunction(EmptyElement, Object);
			return Ok;
		}
	}

	bool BootstrapGenerateSolutionArchiveFunction(Element& Domain, Element& Range)
	{
		using namespace BootstrapIntentionalitySuperIndex;

		const std::string LibFolder = "..\\..\\KRS\\Bootstrap_KRS\\";
		const std::string PlanFolder = "..\\..\\KRS\\Data\\KRS_Solution\\";
		(void)Domain;

		CreateDirectoryA("..\\..\\KRS\\Bootstrap_KRS", nullptr);

		// ===== 自举方案知识化（Solution Archive）=====
		// 档案段 ISIOffset+40..+47（8 方案占满；与内核启动方案 +40 同约定），
		// 伴随对象自 ISIOffset+48 起（+10..+39 预留为描述单元扩展区）。
		const char* PlanNames[8] = {
			"BootstrapInspireLoop", "BootstrapInspireInitialize",
			"BootstrapInspireDispatch", "BootstrapInspireBuild",
			"BootstrapInspireCleanupA", "BootstrapInspireLogoutA",
			"BootstrapInspireCleanupB", "BootstrapInspireLogoutB" };
		unsigned int ArchiveBase = ISIOffset + 40;
		unsigned int CursorSI = ISIOffset + 48;
		unsigned int LibEndSI = CursorSI - 1;
		bool PlanOk = true;

		for (unsigned int midP = 0; midP < 8 && PlanOk; midP++) {
			Element SLM;
			std::string LanPath = PlanFolder + PlanNames[midP] + ".lan";
			std::string PiPath = PlanFolder + PlanNames[midP] + ".pi";
			bool Compiled = CompilePlanSLM(LanPath.c_str(), PiPath.c_str(), SLM);
			if (!Compiled) {
				std::cout << "  [archive] compile failed: " << PlanNames[midP] << std::endl;
				PlanOk = false;
				break;
			}

			Element DomainO, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
			NewUIntElementFunction(EmptyElement, UU);
			GetUIntElement(UU) = 6;
			UIntNewElementOrderFunction(UU, DomainO);
			ReleaseElementFunction(EmptyElement, UU);

			NewUIntElementFunction(EmptyElement, ISIOff);
			NewUIntElementFunction(EmptyElement, ArcSI);
			NewUIntElementFunction(EmptyElement, CurSI);
			GetUIntElement(ISIOff) = ISIOffset;
			GetUIntElement(ArcSI) = ArchiveBase + midP;
			GetUIntElement(CurSI) = CursorSI;

			GetEleOrder(DomainO, 0) |= ISIOff;
			GetEleOrder(DomainO, 1) |= ArcSI;
			GetEleOrder(DomainO, 2) |= CurSI;
			GetEleOrder(DomainO, 3) |= SLM;

			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				unsigned int NameLen = (unsigned int)strlen(PlanNames[midP]) + 1;
				GetUIntElement(NU) = NameLen;
				ResizeElementFunction(NU, NameStream);
				memcpy_s(NameStream.KeySpace, NameLen, PlanNames[midP], NameLen);
				ReleaseElementFunction(EmptyElement, NU);
			}
			GetEleOrder(DomainO, 4) |= NameStream;

			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				unsigned int FolderLen = (unsigned int)LibFolder.size() + 1;
				GetUIntElement(NU) = FolderLen;
				ResizeElementFunction(NU, FolderEl);
				memcpy_s(FolderEl.KeySpace, FolderLen, LibFolder.c_str(), FolderLen);
				ReleaseElementFunction(EmptyElement, NU);
			}
			GetEleOrder(DomainO, 5) |= FolderEl;

			NewBoolElementFunction(EmptyElement, BoolOut);
			SolutionArchiveWriteObjectsFunction(DomainO, BoolOut);
			PlanOk = GetBoolElement(BoolOut);
			if (!PlanOk) {
				std::cout << "  [archive] write failed: " << PlanNames[midP]
					<< " cursor=" << CursorSI << std::endl;
			}
			CursorSI = GetUIntElement(CurSI);
			if (PlanOk) LibEndSI = CursorSI - 1;

			ReleaseElementFunction(EmptyElement, BoolOut);
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 3));
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 4));
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 5));
			ReleaseElementFunction(EmptyElement, DomainO);
			ReleaseElementFunction(EmptyElement, ISIOff);
			ReleaseElementFunction(EmptyElement, ArcSI);
			ReleaseElementFunction(EmptyElement, CurSI);
			ReleaseElementFunction(EmptyElement, NameStream);
			ReleaseElementFunction(EmptyElement, FolderEl);

			ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
		}

		// ===== 启发性父任务海报方案归档 =====
		// 每固定父任务键一份专属海报（前置图空、后置图单 Pending 节点），
		// 头槽 ISIOffset+0x100 起、伴随对象续接 CursorSI；通用兜底海报
		// InspireTaskPost 一并归档（动态键与注册表未命中时使用）。
		const char* PosterNames[10] = {
			"LoopPost", "HeuristicAPost", "HeuristicBPost",
			"ContextConstructPost", "ConstructPost",
			"CleanupAPost", "LogoutAPost", "CleanupBPost", "LogoutBPost",
			"InspireTaskPost" };
		for (unsigned int midP = 0; midP < 10 && PlanOk; midP++) {
			Element SLM;
			std::string LanPath = PlanFolder + PosterNames[midP] + ".lan";
			std::string PiPath = PlanFolder + PosterNames[midP] + ".pi";
			bool Compiled = CompilePlanSLM(LanPath.c_str(), PiPath.c_str(), SLM);
			if (!Compiled) {
				std::cout << "  [archive] poster compile failed: " << PosterNames[midP] << std::endl;
				PlanOk = false;
				break;
			}

			Element DomainO, UU, ISIOff, ArcSI, CurSI, NameStream, FolderEl, BoolOut;
			NewUIntElementFunction(EmptyElement, UU);
			GetUIntElement(UU) = 6;
			UIntNewElementOrderFunction(UU, DomainO);
			ReleaseElementFunction(EmptyElement, UU);

			NewUIntElementFunction(EmptyElement, ISIOff);
			NewUIntElementFunction(EmptyElement, ArcSI);
			NewUIntElementFunction(EmptyElement, CurSI);
			GetUIntElement(ISIOff) = ISIOffset;
			GetUIntElement(ArcSI) = ISIOffset + 0x100 + midP;
			GetUIntElement(CurSI) = CursorSI;

			GetEleOrder(DomainO, 0) |= ISIOff;
			GetEleOrder(DomainO, 1) |= ArcSI;
			GetEleOrder(DomainO, 2) |= CurSI;
			GetEleOrder(DomainO, 3) |= SLM;

			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				unsigned int NameLen = (unsigned int)strlen(PosterNames[midP]) + 1;
				GetUIntElement(NU) = NameLen;
				ResizeElementFunction(NU, NameStream);
				memcpy_s(NameStream.KeySpace, NameLen, PosterNames[midP], NameLen);
				ReleaseElementFunction(EmptyElement, NU);
			}
			GetEleOrder(DomainO, 4) |= NameStream;

			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				unsigned int FolderLen = (unsigned int)LibFolder.size() + 1;
				GetUIntElement(NU) = FolderLen;
				ResizeElementFunction(NU, FolderEl);
				memcpy_s(FolderEl.KeySpace, FolderLen, LibFolder.c_str(), FolderLen);
				ReleaseElementFunction(EmptyElement, NU);
			}
			GetEleOrder(DomainO, 5) |= FolderEl;

			NewBoolElementFunction(EmptyElement, BoolOut);
			SolutionArchiveWriteObjectsFunction(DomainO, BoolOut);
			PlanOk = GetBoolElement(BoolOut);
			if (!PlanOk) {
				std::cout << "  [archive] poster write failed: " << PosterNames[midP]
					<< " cursor=" << CursorSI << std::endl;
			}
			CursorSI = GetUIntElement(CurSI);
			if (PlanOk) LibEndSI = CursorSI - 1;

			ReleaseElementFunction(EmptyElement, BoolOut);
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 3));
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 4));
			ZeroElementFunction(EmptyElement, GetEleOrder(DomainO, 5));
			ReleaseElementFunction(EmptyElement, DomainO);
			ReleaseElementFunction(EmptyElement, ISIOff);
			ReleaseElementFunction(EmptyElement, ArcSI);
			ReleaseElementFunction(EmptyElement, CurSI);
			ReleaseElementFunction(EmptyElement, NameStream);
			ReleaseElementFunction(EmptyElement, FolderEl);

			ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
		}
		if (PlanOk && ISIOffset + 0x10A - 1 > LibEndSI) {
			LibEndSI = ISIOffset + 0x10A - 1;
		}

		if (!PlanOk) {
			std::cout << "Bootstrap solution archive generation failed." << std::endl;
			GetBoolElement(Range) = false;
			return true;
		}
		std::cout << "  [archive] LibEndSI=" << LibEndSI << std::endl;

		// ===== 区间登记更新：SIID（+3）与第一存储页（+1）的 EndSI → LibEndSI =====
		// 区间2（BootstrapInspireSolution=0x28100 单点段）保持不变。
		if (!RewriteRangeObject(LibFolder, ISIOffset + 3, LibEndSI, 0)) {
			std::cout << "  [archive] SIID rewrite failed" << std::endl;
			GetBoolElement(Range) = false;
			return true;
		}
		if (!RewriteRangeObject(LibFolder, ISIOffset + 1, LibEndSI,
			ISIOffset)) {
			std::cout << "  [archive] page rewrite failed" << std::endl;
			GetBoolElement(Range) = false;
			return true;
		}

		GetBoolElement(Range) = true;
		return true;
	}

	Map BootstrapGenerateSolutionArchive(&NullElementSet, &NullElementSet,
		BootstrapGenerateSolutionArchiveFunction);
}
