#include"SolutionArchive.h"

#include<windows.h>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Language/h.cpp/All_Language.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Solution/h.cpp/All_Solution.h"

#include<string>
#include<iostream>

namespace Q_A {

	using namespace SolutionLanguageExplainManager_Struct;
	using namespace SolutionArchive_Struct;
	using namespace IntentionalitySuperIndex;

	namespace {
		// 新建流元素（UTF-8/二进制内容由调用方填充）。
		void MakeStream(const char* Data, unsigned int Size, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Size;
			ResizeElementFunction(U, Out);
			if (Size && Data) {
				memcpy_s(Out.KeySpace, Size, Data, Size);
			}
			ReleaseElementFunction(EmptyElement, U);
		}

		// UTF-16 → GBK 名流（含 NUL 结尾）。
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
		void ObjectAddPair(Element& Object, unsigned int QualityUInt, Element& Material)
		{
			Element Quality;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = QualityUInt;
			UIntToSuperIndexFunction(U, Quality);
			ReleaseElementFunction(EmptyElement, U);

			AddIntentionalityObjectFunction(Quality, Object);

			Element Pair, Idx;
			NewOrderedPairFunction(EmptyElement, Pair);
			NewUIntElementFunction(EmptyElement, Idx);

			GetEleOrder(Pair, 0) |= Quality;
			GetEleOrder(Pair, 1) |= Object;
			SelectIntentionalityObjectFunction(Pair, Idx);

			GetEleOrder(Pair, 0) |= Idx;
			GetEleOrder(Pair, 1) &= Material;
			PutIntentionalityObjectFunction(Pair, Object);

			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, Idx);
			ReleaseElementFunction(EmptyElement, Quality);
		}

		// 对象加"SI 引用"槽：质料为 2 字节超索引编码。
		void ObjectAddSISlot(Element& Object, unsigned int QualityUInt, unsigned int TargetSI)
		{
			Element U, SI;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = TargetSI;
			UIntToSuperIndexFunction(U, SI);
			ReleaseElementFunction(EmptyElement, U);
			ObjectAddPair(Object, QualityUInt, SI);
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

		// 从 EES 读意向性对象：域必须是 3 元 {语境SI, 对象SI, EES}。
		// CtxHint 为语境 SI 缓存：已知时直接读（不遍历 EES，避免读取成功后
		// EES 索引被重排导致 SubEES 视图失效）；未知（UINT_MAX）时遍历
		// SubEES 列表逐个试读，成功后写回 CtxHint。
		bool ReadObjectFromEES(Element& EES, unsigned int SIUInt, Element& Object,
			unsigned int& CtxHint)
		{
			using namespace EES_Base_Struct;

			Element U, ObjSI;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = SIUInt;
			UIntToSuperIndexFunction(U, ObjSI);
			ReleaseElementFunction(EmptyElement, U);

			Element ParaOrder;
			Element U3;
			NewUIntElementFunction(EmptyElement, U3);
			GetUIntElement(U3) = 3;
			UIntNewElementOrderFunction(U3, ParaOrder);
			ReleaseElementFunction(EmptyElement, U3);

			bool Ok = false;

			// 已知语境：直接 3 元读。
			if (CtxHint != UINT_MAX) {
				Element CU, CtxSI;
				NewUIntElementFunction(EmptyElement, CU);
				GetUIntElement(CU) = CtxHint;
				UIntToSuperIndexFunction(CU, CtxSI);
				ReleaseElementFunction(EmptyElement, CU);
				try {
					GetEleOrder(ParaOrder, 0) |= CtxSI;
					GetEleOrder(ParaOrder, 1) |= ObjSI;
					GetEleOrder(ParaOrder, 2) |= EES;
					ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
					Ok = !NullElementSetTest(Object, NullElementSet) &&
						GetEleOrderSize(Object) > 0;
				}
				catch (...) {
					Ok = false;
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				ReleaseElementFunction(EmptyElement, CtxSI);
				if (Ok) {
					ReleaseElementFunction(EmptyElement, ParaOrder);
					ReleaseElementFunction(EmptyElement, ObjSI);
					return true;
				}
			}

			Element& SubEESList = GetEleOrder(EES, EESSubEES);
			if (ElementOrderSetTest(SubEESList, ElementOrderSet)) {
				unsigned int Count = GetEleOrderSize(SubEESList);
				for (unsigned int i = 0; i < Count && !Ok; i++) {
					Element& SubItem = GetEleOrder(SubEESList, i);
					if (!ElementOrderSetTest(SubItem, ElementOrderSet) ||
						GetEleOrderSize(SubItem) <= SubEESSuperIndex) {
						continue;
					}
					Element& CtxSI = GetEleOrder(SubItem, SubEESSuperIndex);
					{
						unsigned int CtxVal = 0;
						try { Element CU; NewUIntElementFunction(EmptyElement, CU);
							SuperIndexToUIntFunction(CtxSI, CU);
							CtxVal = GetUIntElement(CU);
							ReleaseElementFunction(EmptyElement, CU); } catch (...) {}
					}
					try {
						GetEleOrder(ParaOrder, 0) |= CtxSI;
						GetEleOrder(ParaOrder, 1) |= ObjSI;
						GetEleOrder(ParaOrder, 2) |= EES;
						ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
						Ok = !NullElementSetTest(Object, NullElementSet) &&
							GetEleOrderSize(Object) > 0;
						if (Ok) {
							unsigned int CtxVal = 0;
							try {
								Element CU;
								NewUIntElementFunction(EmptyElement, CU);
								SuperIndexToUIntFunction(CtxSI, CU);
								CtxVal = GetUIntElement(CU);
								ReleaseElementFunction(EmptyElement, CU);
							}
							catch (...) {
							}
							CtxHint = CtxVal;
						}
					}
					catch (...) {
						Ok = false;
					}
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				}
			}
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ObjSI);
			return Ok;
		}

		// 读对象指定质性槽的质料（视图；调用方 Zero）。失败返回 false。
		bool ReadObjectSlot(Element& Object, unsigned int QualityUInt, Element& Material)
		{
			Element U, Quality;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = QualityUInt;
			UIntToSuperIndexFunction(U, Quality);
			ReleaseElementFunction(EmptyElement, U);

			Element Pair, Idx;
			NewOrderedPairFunction(EmptyElement, Pair);
			NewUIntElementFunction(EmptyElement, Idx);

			GetEleOrder(Pair, 0) |= Quality;
			GetEleOrder(Pair, 1) |= Object;
			SelectIntentionalityObjectFunction(Pair, Idx);
			if (GetUIntElement(Idx) == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, Pair);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Quality);
				return false;
			}

			bool Ok = false;
			try {
				GetEleOrder(Pair, 0) |= Idx;
				GetEleOrder(Pair, 1) |= Object;
				ReadIntentionalityObjectFunction(Pair, Material);
				Ok = true;
			}
			catch (...) {
				Ok = false;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, Idx);
			ReleaseElementFunction(EmptyElement, Quality);
			return Ok;
		}

		// 读"SI 引用"槽：质料为超索引编码 → 目标 SI UInt。
		bool ReadObjectSISlot(Element& Object, unsigned int QualityUInt, unsigned int& TargetSI)
		{
			Element Mat;
			NewUIntElementFunction(EmptyElement, Mat);
			if (!ReadObjectSlot(Object, QualityUInt, Mat)) {
				ReleaseElementFunction(EmptyElement, Mat);
				return false;
			}
			bool Ok = false;
			try {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				SuperIndexToUIntFunction(Mat, U);
				TargetSI = GetUIntElement(U);
				ReleaseElementFunction(EmptyElement, U);
				Ok = true;
			}
			catch (...) {
				Ok = false;
			}
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseElementFunction(EmptyElement, Mat);
			return Ok;
		}

		// 读 CannedData 流对象：Object → 流（视图；调用方 Zero）。
		// CannedQuality = ISIOffset(库) + CannedData —— 必须由调用方传入
		// （全局 ISIOffset 是内核库偏移，非本库偏移）。
		bool ReadCannedStream(Element& Object, Element& Stream,
			unsigned int CannedQuality)
		{
			Element Mat;
			NewUIntElementFunction(EmptyElement, Mat);
			if (!ReadObjectSlot(Object, CannedQuality, Mat)) {
				ReleaseElementFunction(EmptyElement, Mat);
				return false;
			}
			// 质料本身即流（CannedData 槽的质料按字节复制）
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Mat.Size;
			ResizeElementFunction(U, Stream);
			if (Mat.Size) memcpy_s(Stream.KeySpace, Mat.Size, Mat.KeySpace, Mat.Size);
			ReleaseElementFunction(EmptyElement, U);
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseElementFunction(EmptyElement, Mat);
			return true;
		}
		// 读对象文件（意向性对象序列化格式）。
		bool ReadObjectFile(const std::string& Path, Element& Object)
		{
			Element Address;
			Element NU;
			NewUIntElementFunction(EmptyElement, NU);
			GetUIntElement(NU) = (unsigned int)Path.size() + 1;
			ResizeElementFunction(NU, Address);
			memcpy_s(Address.KeySpace, Address.Size, Path.c_str(), Address.Size);
			ReleaseElementFunction(EmptyElement, NU);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			if (!OpenFstreamFunction(Address, Fstream)) {
				ReleaseElementFunction(EmptyElement, Address);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			ReleaseElementFunction(EmptyElement, Address);
			bool Ok = true;
			try {
				FstreamReadIntentionalityObjectFunction(Fstream, Object);
			}
			catch (...) {
				Ok = false;
			}
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return Ok;
		}

		// 合并库记录直读：扫 merged.txt 的 SI 前置记录（E{SI}+{对}+序偶），
		// 字节比对定位对象——多文件归档对象并入 merged.txt 后档案链仍可读。
		bool ReadMergedRecord(const std::string& Path, unsigned int SI, Element& Object)
		{
			Element Address;
			Element NU;
			NewUIntElementFunction(EmptyElement, NU);
			GetUIntElement(NU) = (unsigned int)Path.size() + 1;
			ResizeElementFunction(NU, Address);
			memcpy_s(Address.KeySpace, Address.Size, Path.c_str(), Address.Size);
			ReleaseElementFunction(EmptyElement, NU);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			if (!OpenFstreamFunction(Address, Fstream)) {
				ReleaseElementFunction(EmptyElement, Address);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			ReleaseElementFunction(EmptyElement, Address);

			Element U, SIT;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = SI;
			UIntToSuperIndexFunction(U, SIT);
			ReleaseElementFunction(EmptyElement, U);

			bool Found = false;
			while (true) {
				Element Rec;
				try {
					FstreamReadIntentionalityObjectSuperIndexFunction(Fstream, Rec);
				}
				catch (...) {
					break;
				}
				if (GetEleOrderSize(Rec) >= 2 &&
					GetEleOrder(Rec, 0).KeySpace != nullptr &&
					GetEleOrder(Rec, 0).Size == SIT.Size &&
					memcmp(GetEleOrder(Rec, 0).KeySpace, SIT.KeySpace, SIT.Size) == 0) {
					Object &= GetEleOrder(Rec, 1);
					ZeroElementFunction(EmptyElement, GetEleOrder(Rec, 0));
					Found = true;
					ReleaseElementFunction(EmptyElement, Rec);
					break;
				}
				ReleaseElementFunction(EmptyElement, Rec);
			}
			ReleaseElementFunction(EmptyElement, SIT);
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return Found;
		}
	}

	bool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range)
	{
		Element& SLM = Domain;
		Element& Streams = Range;

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		Element& First = GetEleOrder(SLM, SL_FirstMap);
		Element& Secound = GetEleOrder(SLM, SL_SecoundMap);

		// 前图（SBRQAFM）
		SolutionLanguageNodeOrderMapInformationToDataFunction(First, GetEleOrder(Streams, Stream_MapInformation));
		SolutionLanguageNodeOrderStateToDataFunction(First, GetEleOrder(Streams, Stream_State));
		SolutionLanguageNodeOrderInsideLinkToDataFunction(First, GetEleOrder(Streams, Stream_InsideLink));
		SolutionLanguageNodeOrderDomainParameterToDataFunction(First, GetEleOrder(Streams, Stream_DomainParameter));

		// 后图（SARQAFM）——SolutionFactory 实际执行该图
		SolutionLanguageNodeOrderMapInformationToDataFunction(Secound, GetEleOrder(Streams, Stream_S_MapInformation));
		SolutionLanguageNodeOrderStateToDataFunction(Secound, GetEleOrder(Streams, Stream_S_State));
		SolutionLanguageNodeOrderInsideLinkToDataFunction(Secound, GetEleOrder(Streams, Stream_S_InsideLink));
		SolutionLanguageNodeOrderDomainParameterToDataFunction(Secound, GetEleOrder(Streams, Stream_S_DomainParameter));

		SolutionLanguageParameterDictionariesToDataFunction(
			GetEleOrder(SLM, SL_MapParameter), GetEleOrder(Streams, Stream_Parameter));
		LoginOutInformationDictionariesToDataFunction(
			GetEleOrder(SLM, SL_LoginInformation), GetEleOrder(Streams, Stream_Login));
		LoginOutInformationDictionariesToDataFunction(
			GetEleOrder(SLM, SL_LogoutInformation), GetEleOrder(Streams, Stream_Logout));
		SolutionLanguageContextDictionariesToDataFunction(
			GetEleOrder(SLM, SL_MPContext), GetEleOrder(Streams, Stream_Context));

		return true;
	}

	Map SolutionArchiveSerializeSLM(&SolutionLanguageExplainManager, &NullElementSet,
		SolutionArchiveSerializeSLMFunction);

	bool SolutionArchiveDeserializeSLMFunction(Element& Domain, Element& Range)
	{
		Element& Streams = Domain;
		Element& SLM = Range;

		Element& First = GetEleOrder(SLM, SL_FirstMap);
		Element& Secound = GetEleOrder(SLM, SL_SecoundMap);

		DataConstructSolutionLanguageNodeOrderMapInformationFunction(
			GetEleOrder(Streams, Stream_MapInformation), First);
		DataConstructSolutionLanguageNodeOrderStateFunction(
			GetEleOrder(Streams, Stream_State), First);
		DataConstructSolutionLanguageNodeOrderInsideLinkFunction(
			GetEleOrder(Streams, Stream_InsideLink), First);
		DataConstructSolutionLanguageNodeOrderDomainParameterFunction(
			GetEleOrder(Streams, Stream_DomainParameter), First);

		DataConstructSolutionLanguageNodeOrderMapInformationFunction(
			GetEleOrder(Streams, Stream_S_MapInformation), Secound);
		DataConstructSolutionLanguageNodeOrderStateFunction(
			GetEleOrder(Streams, Stream_S_State), Secound);
		DataConstructSolutionLanguageNodeOrderInsideLinkFunction(
			GetEleOrder(Streams, Stream_S_InsideLink), Secound);
		DataConstructSolutionLanguageNodeOrderDomainParameterFunction(
			GetEleOrder(Streams, Stream_S_DomainParameter), Secound);

		DataConstructSolutionLanguageParameterDictionariesFunction(
			GetEleOrder(Streams, Stream_Parameter), GetEleOrder(SLM, SL_MapParameter));
		DataConstructLoginOutInformationDictionariesFunction(
			GetEleOrder(Streams, Stream_Login), GetEleOrder(SLM, SL_LoginInformation));
		DataConstructLoginOutInformationDictionariesFunction(
			GetEleOrder(Streams, Stream_Logout), GetEleOrder(SLM, SL_LogoutInformation));
		DataConstructSolutionLanguageContextDictionariesFunction(
			GetEleOrder(Streams, Stream_Context), GetEleOrder(SLM, SL_MPContext));

		return true;
	}

	Map SolutionArchiveDeserializeSLM(&NullElementSet, &SolutionLanguageExplainManager,
		SolutionArchiveDeserializeSLMFunction);

	bool SolutionArchiveWriteObjectsFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;

		unsigned int ISIOffsetValue = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int ArchiveSI = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int CursorSI = GetUIntElement(GetEleOrder(Domain, 2));
		Element& SLM = GetEleOrder(Domain, 3);
		Element& NameStream = GetEleOrder(Domain, 4);

		// 剩余 15 对象 SI：顺序分配，跳过档案 SI 与其保留段（40..47）。
		auto NextObjectSI = [&](unsigned int& Out) {
			unsigned int Guard = 0;
			while (Guard++ < 64) {
				unsigned int Offset = CursorSI >= ISIOffsetValue ?
					CursorSI - ISIOffsetValue : CursorSI;
				if (Offset >= 40 && Offset <= 47) { CursorSI = ISIOffsetValue + 48; continue; }
				Out = CursorSI++;
				return true;
			}
			return false;
		};

		std::string LibFolder;
		if (GetEleOrderSize(Domain) > 5 && GetEleOrder(Domain, 5).KeySpace != nullptr) {
			LibFolder.assign(GetEleOrder(Domain, 5).KeySpace, GetEleOrder(Domain, 5).Size);
			while (!LibFolder.empty() &&
				(LibFolder.back() == '\0' || LibFolder.back() == '\n' ||
				 LibFolder.back() == '\r')) {
				LibFolder.pop_back();
			}
		}

		// 12 流
		Element Streams;
		SolutionArchiveSerializeSLMFunction(SLM, Streams);

		// 15 个对象 SI：8 数据（前图4+后图4）+ 2 图 + 1 Info + 4 参数
		unsigned int SIs[15];
		for (int i = 0; i < 15; i++) {
			if (!NextObjectSI(SIs[i])) {
				ReleaseElementFunction(EmptyElement, Streams);
				return false;
			}
		}
		unsigned int FMI[4] = { SIs[0], SIs[1], SIs[2], SIs[3] };
		unsigned int SMI[4] = { SIs[4], SIs[5], SIs[6], SIs[7] };
		unsigned int FMapSI = SIs[8];
		unsigned int SMapSI = SIs[9];
		unsigned int InfoSI = SIs[10];
		unsigned int PRMSI[4] = { SIs[11], SIs[12], SIs[13], SIs[14] };

		bool Ok = true;

		// 8 个图数据对象（流 0..7）与 4 个参数字典对象（流 8..11）
		for (int i = 0; i < 8 && Ok; i++) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Mat;
			Element& Src = GetEleOrder(Streams, i);
			MakeStream(Src.KeySpace, Src.Size, Mat);
			ObjectAddPair(Obj, ISIOffsetValue + CannedData, Mat);
			unsigned int TargetSI = (i < 4) ? FMI[i] : SMI[i - 4];
			Ok = WriteObjectFile(LibFolder + std::to_string(TargetSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Mat;
			Element& Src = GetEleOrder(Streams, 8 + i);
			MakeStream(Src.KeySpace, Src.Size, Mat);
			ObjectAddPair(Obj, ISIOffsetValue + CannedData, Mat);
			Ok = WriteObjectFile(LibFolder + std::to_string(PRMSI[i]) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 两个图对象（各含 4 件套槽）
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案前问题流图", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(FMapSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案后问题流图", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(SMapSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// Info 对象：ShowStream + 两图槽 + 4 参数字典槽
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			MakeGBKStream(L"解决方案信息字典信息集合", NameCopy);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SBRQAFM, FMapSI);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SARQAFM, SMapSI);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SRPI, PRMSI[0]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SLIPI, PRMSI[1]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SLOPI, PRMSI[2]);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SRCI, PRMSI[3]);
			Ok = WriteObjectFile(LibFolder + std::to_string(InfoSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 档案对象：ShowStream + SolutionInformationManager 槽
		if (Ok) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element NameCopy;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = NameStream.Size;
			ResizeElementFunction(U, NameCopy);
			if (NameStream.Size) memcpy_s(NameCopy.KeySpace, NameStream.Size,
				NameStream.KeySpace, NameStream.Size);
			ReleaseElementFunction(EmptyElement, U);
			ObjectAddPair(Obj, ISIOffsetValue + ShowStream, NameCopy);
			ObjectAddSISlot(Obj, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
			Ok = WriteObjectFile(LibFolder + std::to_string(ArchiveSI) + ".txt", Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		ReleaseElementFunction(EmptyElement, Streams);

		GetUIntElement(GetEleOrder(Domain, 2)) = CursorSI;
		GetBoolElement(Range) = Ok;
		return true;
	}

	Map SolutionArchiveWriteObjects(&ElementOrderSet, &BoolSet,
		SolutionArchiveWriteObjectsFunction);

	bool SolutionArchiveRead(Element& EES, unsigned int ISIOffsetValue,
		unsigned int ArchiveSI, Element& SLM)
	{
		// 档案 → Info
		Element Archive;
		unsigned int CtxHint = UINT_MAX;
		if (!ReadObjectFromEES(EES, ArchiveSI, Archive, CtxHint)) {
			ReleaseElementFunction(EmptyElement, Archive);
			return false;
		}
		unsigned int InfoSI = 0;
		bool Ok = ReadObjectSISlot(Archive, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
		ZeroElementFunction(EmptyElement, Archive);
		ZeroElementFunction(EmptyElement, Archive);
		if (!Ok) return false;

		// Info → 两图 + 4 参数字典
		Element Info;
		if (!ReadObjectFromEES(EES, InfoSI, Info, CtxHint)) {
			ReleaseElementFunction(EmptyElement, Info);
			return false;
		}
		unsigned int FMapSI = 0, SMapSI = 0;
		unsigned int PrmSI[4] = { 0, 0, 0, 0 };
		Ok = ReadObjectSISlot(Info, ISIOffsetValue + SA_SBRQAFM, FMapSI);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SARQAFM, SMapSI);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SRPI, PrmSI[0]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SLIPI, PrmSI[1]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SLOPI, PrmSI[2]);
		Ok = Ok && ReadObjectSISlot(Info, ISIOffsetValue + SA_SRCI, PrmSI[3]);
		ZeroElementFunction(EmptyElement, Info);
		ZeroElementFunction(EmptyElement, Info);
		if (!Ok) return false;

		// 两图 → 各 4 件套 SI
		unsigned int FMI[4] = { 0, 0, 0, 0 };
		unsigned int SMI[4] = { 0, 0, 0, 0 };
		{
			Element MapObj;
			if (!ReadObjectFromEES(EES, FMapSI, MapObj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ZeroElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}
		{
			Element MapObj;
			if (!ReadObjectFromEES(EES, SMapSI, MapObj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			Ok = Ok && ReadObjectSISlot(MapObj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ZeroElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}

		// 收集 12 流
		Element Streams;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		unsigned int CannedQuality = ISIOffsetValue + IntentionalitySuperIndex::CannedData;
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, FMI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, SMI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 4 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObjectFromEES(EES, PrmSI[i], Obj, CtxHint)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 8 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ZeroElementFunction(EmptyElement, Obj);
		}

		if (Ok) {
			try {
				SolutionArchiveDeserializeSLMFunction(Streams, SLM);
			}
			catch (...) {
				Ok = false;
			}
		}

		ReleaseElementFunction(EmptyElement, Streams);
		return Ok;
	}

	bool SolutionArchiveReadFromFolder(const std::string& Folder, unsigned int ISIOffsetValue,
		unsigned int ArchiveSI, Element& SLM)
	{
		std::string Dir = Folder;
		if (!Dir.empty() && Dir.back() != '\\' && Dir.back() != '/') Dir += '\\';

		auto ReadObj = [&](unsigned int SIUInt, Element& Object) -> bool {
			return ReadObjectFile(Dir + std::to_string(SIUInt) + ".txt", Object) ||
				ReadMergedRecord(Dir + "merged.txt", SIUInt, Object);
		};
		auto SlotSI = [&](Element& Object, unsigned int QualityUInt, unsigned int& TargetSI) -> bool {
			Element Mat;
			NewUIntElementFunction(EmptyElement, Mat);
			bool Ok = ReadObjectSlot(Object, QualityUInt, Mat);
			if (Ok) {
				try {
					Element U;
					NewUIntElementFunction(EmptyElement, U);
					SuperIndexToUIntFunction(Mat, U);
					TargetSI = GetUIntElement(U);
					ReleaseElementFunction(EmptyElement, U);
				}
				catch (...) {
					Ok = false;
				}
			}
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseElementFunction(EmptyElement, Mat);
			return Ok;
		};

		Element Archive;
		if (!ReadObj(ArchiveSI, Archive)) {
			ReleaseElementFunction(EmptyElement, Archive);
			return false;
		}
		unsigned int InfoSI = 0;
		bool Ok = SlotSI(Archive, ISIOffsetValue + SA_SolutionInformationManager, InfoSI);
		ZeroElementFunction(EmptyElement, Archive);
		ReleaseElementFunction(EmptyElement, Archive);
		if (!Ok) return false;

		Element Info;
		if (!ReadObj(InfoSI, Info)) {
			ReleaseElementFunction(EmptyElement, Info);
			return false;
		}
		unsigned int FMapSI = 0, SMapSI = 0;
		unsigned int PrmSI[4] = { 0, 0, 0, 0 };
		Ok = SlotSI(Info, ISIOffsetValue + SA_SBRQAFM, FMapSI);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SARQAFM, SMapSI);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRPI, PrmSI[0]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLIPI, PrmSI[1]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SLOPI, PrmSI[2]);
		Ok = Ok && SlotSI(Info, ISIOffsetValue + SA_SRCI, PrmSI[3]);
		ZeroElementFunction(EmptyElement, Info);
		ReleaseElementFunction(EmptyElement, Info);
		if (!Ok) return false;

		unsigned int FMI[4] = { 0, 0, 0, 0 };
		unsigned int SMI[4] = { 0, 0, 0, 0 };
		{
			Element MapObj;
			if (!ReadObj(FMapSI, MapObj)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = SlotSI(MapObj, ISIOffsetValue + SA_QAFMSMI, FMI[0]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSNSI, FMI[1]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSILI, FMI[2]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSDI, FMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ReleaseElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}
		{
			Element MapObj;
			if (!ReadObj(SMapSI, MapObj)) {
				ReleaseElementFunction(EmptyElement, MapObj);
				return false;
			}
			Ok = SlotSI(MapObj, ISIOffsetValue + SA_QAFMSMI, SMI[0]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSNSI, SMI[1]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSILI, SMI[2]);
			Ok = Ok && SlotSI(MapObj, ISIOffsetValue + SA_QAFMSDI, SMI[3]);
			ZeroElementFunction(EmptyElement, MapObj);
			ReleaseElementFunction(EmptyElement, MapObj);
			if (!Ok) return false;
		}

		Element Streams;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = StreamCount;
		UIntNewElementOrderFunction(U, Streams);
		ReleaseElementFunction(EmptyElement, U);

		unsigned int CannedQuality = ISIOffsetValue + IntentionalitySuperIndex::CannedData;
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(FMI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(SMI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 4 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}
		for (int i = 0; i < 4 && Ok; i++) {
			Element Obj;
			if (!ReadObj(PrmSI[i], Obj)) {
				ReleaseElementFunction(EmptyElement, Obj);
				Ok = false;
				break;
			}
			Ok = ReadCannedStream(Obj, GetEleOrder(Streams, 8 + i), CannedQuality);
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
		}

		if (Ok) {
			try {
				SolutionArchiveDeserializeSLMFunction(Streams, SLM);
			}
			catch (...) {
				Ok = false;
			}
		}

		ReleaseElementFunction(EmptyElement, Streams);
		return Ok;
	}

	bool SolutionArchiveLoadSLMFunction(Element& Domain, Element& Range)
	{
		Element& EES = GetEleOrder(Domain, 0);
		unsigned int ISIOffsetValue = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int ArchiveSI = GetUIntElement(GetEleOrder(Domain, 2));
		return SolutionArchiveRead(EES, ISIOffsetValue, ArchiveSI, Range);
	}

	Map SolutionArchiveLoadSLM(&ElementOrderSet, &SolutionLanguageExplainManager,
		SolutionArchiveLoadSLMFunction);
}
