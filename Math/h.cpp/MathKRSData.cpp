#include"MathKRSData.h"
#include"MathIntentionalitySuperIndex.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<fstream>

namespace Q_A {
	namespace {
		using namespace MathIntentionalitySuperIndex;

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

	bool MathGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		using namespace MathIntentionalitySuperIndex;

		const std::string LibFolder = "..\\..\\KRS\\Math_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		(void)Domain;
		(void)Range;

		Element U;
		NewUIntElementFunction(EmptyElement, U);

		// ===== 1. 库内六个对象 =====
		// 2752512 ISIMI：CannedData = [页数=1][{size,SI(首页)}]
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
			MakeGBKStream(L"数学知识库管理者", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "2752512.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 2752513 第一存储页：CannedData = EmptyOrder [count=1][页SI][{2752512,2752517}]
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element PageSI, BeginSI, EndSI;
			MakeSI(ISIOffset + One_SuperIndex, PageSI);
			MakeSI(ISIOffset + ObjectBegin, BeginSI);
			MakeSI(ISIOffset + ObjectEnd, EndSI);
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
			MakeGBKStream(L"数学知识库第一存储页", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "2752513.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 2752514 包含信息：空对象
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			if (!WriteObjectFile(LibFolder + "2752514.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 2752515 SIID：CannedData = [区间数=1][{2752512,2752517}]
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element BeginSI, EndSI;
			MakeSI(ISIOffset + ObjectBegin, BeginSI);
			MakeSI(ISIOffset + ObjectEnd, EndSI);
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
			MakeGBKStream(L"数学知识库意向性管理者字典", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "2752515.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Quality);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 2752516 基础信息实例：E_Belong_S → CoreKRSBaseInformation；
		//                    CoreKRSMapTable → 2752517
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
			MakeGBKStream(L"数学知识库基础信息", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "2752516.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, BelongQ);
			ReleaseElementFunction(EmptyElement, TableQ);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 2752517 通用映射符号表实例：CannedData = DllElementManager 序列化流
		// [u32 项数]{[u32 符号名长][符号名(含NUL)][u32 类型码=Map_Type(2)]}×N
		// ——与 CoreKRSLoadElementTable/DataToDllElementManager 消费约定一致。
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			const char* Names[] = {
				"UIntAdd", "UIntSub", "UIntMul", "UIntDiv", "UIntMod", "UIntPow",
				"TwoIntAdd", "TwoIntSub", "TwoIntMul", "TwoIntDiv", "IntMod", "IntPow",
				"DoubleAdd", "DoubleSub", "DoubleMul", "DoubleDiv", "DoublePow", "DoubleMod",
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
			MakeGBKStream(L"数学知识库通用映射符号表", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);

			if (!WriteObjectFile(LibFolder + "2752517.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, ShowQ);
		}

		// 强制模式：仅重写库内 6 对象后返回（修复库对象、不动内核登记）。
		{
			char* E = nullptr; size_t EL = 0;
			bool Force = (_dupenv_s(&E, &EL, "MATHKRS_FORCE") == 0 && E != nullptr);
			if (E) free(E);
			if (Force) {
				std::cout << "MathKRS library objects regenerated.\n";
				ReleaseElementFunction(EmptyElement, U);
				return true;
			}
		}

		// ===== 2. 内核侧登记链对象 66055-66059 =====
		const unsigned int KQ_ShowStream = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		const unsigned int KQ_CannedData = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		const unsigned int KQ_StartInfo = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		const unsigned int KQ_DllInfo = IntentionalitySuperIndex::ISIOffset + 41;		// 65577
		const unsigned int KQ_Folder = IntentionalitySuperIndex::ISIOffset + 53;		// 65589
		const unsigned int KQ_Relative = IntentionalitySuperIndex::ISIOffset + 54;	// 65590

		const unsigned int EntrySI = 66055;
		const unsigned int StartInfoSI = 66056;
		const unsigned int DllSI = 66057;
		const unsigned int FolderSI = 66058;
		const unsigned int RelativeSI = 66059;

		// 幂等探测：65558 字典已含登记项 66055 即视为内核侧已完整生成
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
					std::cout << "Math KRS already registered; kernel side skipped.\n";
					ReleaseElementFunction(EmptyElement, U);
					return true;
				}
			}
			else {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}
		}

		// 66055 入口：{ShowStream→名, 65557→启动信息SI}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"数学知识库", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_StartInfo, Q);
			MakeSI(StartInfoSI, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "66055.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 66056 启动信息：{ShowStream→名, 65577→DLL实例, 65589→文件夹实例, 65590→相对地址实例}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"数学知识库启动信息", V);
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
			if (!WriteObjectFile(KernelFolder + "66056.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 66057 DLL 信息：{CannedData→DLL 仓库根相对路径}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\x64\\Debug\\Constant_Base.dll", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"数学知识库动态链接库地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "66057.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 66058 文件夹信息：{CannedData→绝对文件夹地址}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("..\\..\\KRS\\Math_KRS", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"数学知识库文件夹地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "66058.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// 66059 相对地址信息：{CannedData→SIID 文件名}
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Q, V;
			MakeSI(KQ_CannedData, Q);
			MakeStream("2752515.txt", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			MakeSI(KQ_ShowStream, Q);
			MakeGBKStream(L"数学知识库相对地址信息", V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);
			if (!WriteObjectFile(KernelFolder + "66059.txt", Obj)) return false;
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		}

		// ===== 3. 内核 ISID(65539) / 首页(65537) 末区间尾扩展到 66059 =====
		// 守卫：仅当当前末元素解码 UInt < 66059 才就地覆盖；已 ≥66059 则跳过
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
				MakeSI(66059, NewEndSI);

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

				// 解码当前末元素：已是 66059 或更后则本文件无需改动。
				Element LastView;
				LastView.Size = *(unsigned int*)LastElem;
				LastView.KeySpace = LastElem + sizeof(unsigned int);
				Element LastUInt;
				NewUIntElementFunction(EmptyElement, LastUInt);
				SuperIndexToUIntFunction(LastView, LastUInt);
				ZeroElementFunction(EmptyElement, LastView);
				if (GetUIntElement(LastUInt) >= 66059) {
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

		// ===== 4. 内核字典 65558 CannedData 追加登记项 66055（最后一步）=====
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
