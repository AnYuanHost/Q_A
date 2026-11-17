#include"ImGuiCore.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>
#include<fstream>

namespace Q_A {
	namespace {
		using namespace ImGuiCoreIntentionalitySuperIndex;

		// ===== 元素构造小助手（与 Constant/Workshop 生成器同款）=====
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

		// 定长字节流（长度 prefix 无，纯 memcpy 内容）——SI 载荷用。
		void MakeRawBytes(const void* Data, unsigned int Len, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Len;
			ResizeElementFunction(U, Out);
			if (Len != 0) {
				memcpy_s(Out.KeySpace, Out.Size, Data, Len);
			}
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

		// 对象指定质性槽覆盖写质料（有则原位替换，无则 Add）。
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

		// 追加 NUL 结尾字符串字段（KRIR 载荷统一含 NUL）。
		void AppendCStr(std::string& Out, const std::string& Text)
		{
			Out.append(Text);
			Out.push_back('\0');
		}

		// KRIR 记录构建（格式与 Fast_CMD 的 CoreKRSBuildEntryRecord 一致）：
		//   'K''R''I''R' | u8 版本=1 | u8 标志=0 | u16 字段数 | 字段*
		//   字段 := u8 标签 | u32 长度 | 载荷
		//   0x01 名(GBK含NUL)  0x02 文件夹  0x03 相对地址  0x04 字典对象SI
		//   0x05 Dll地址      0x06 依赖流([u32 n]{u32 长, SI 字节}*)
		//   （0x07 附属实例链本期不用——数据化登记项无附属对象）
		constexpr unsigned char KRIR_Name = 0x01;
		constexpr unsigned char KRIR_Folder = 0x02;
		constexpr unsigned char KRIR_Relative = 0x03;
		constexpr unsigned char KRIR_DictSI = 0x04;
		constexpr unsigned char KRIR_Dll = 0x05;
		constexpr unsigned char KRIR_Depend = 0x06;

		void RecordField(std::string& Out, unsigned char Tag, const std::string& Payload)
		{
			if (Payload.empty()) return;
			unsigned int Len = (unsigned int)Payload.size();
			Out.push_back((char)Tag);
			Out.append((char*)&Len, sizeof(unsigned int));
			Out.append(Payload);
		}

		// 构建依赖流：[u32 项数]{u32 长度, SI 字节}*N（同 CoreKRSDependOrderToInformation）。
		std::string BuildDependStream(const std::vector<unsigned int>& Depends)
		{
			std::string Buf;
			unsigned int N = (unsigned int)Depends.size();
			Buf.append((char*)&N, sizeof(unsigned int));
			for (unsigned int Dep : Depends) {
				Element SI;
				MakeSI(Dep, SI);
				unsigned int L = SI.Size;
				Buf.append((char*)&L, sizeof(unsigned int));
				Buf.append(SI.KeySpace, SI.Size);
				ReleaseElementFunction(EmptyElement, SI);
			}
			return Buf;
		}

		// 追加登记项到 65558 字典 CannedData 的 v2 流末尾。
		// v2 流布局（与 KRS_Lib 的 DataToCoreKRSDictionaries 消费约定一致）：
		//   [u32 登记数|0x80000000][u32 页容量][u32 扩容量][u32 保留容量]
		//   逐项 [u32 SI 长, SI][u32 记录长, 记录]（记录可为空 = 空槽项）
		// 旧生成器（Constant/Workshop 早期版本）用的是 v0 布局
		// [count][{u32 长, SI}...]——无版本位、无记录槽，写进现行文件会把
		// 页/扩/留三元组当成第一个 SI 项，这是本期必须避开的坑。
		bool AppendDictEntryV2(const std::string& DictPath, unsigned int EntryUInt,
			const std::string& Record, std::string& Why)
		{
			Element Obj;
			if (!ReadObjectFile(DictPath, Obj)) {
				Why = "read 65558 failed";
				return false;
			}

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (!ObjectReadSlot(Obj, IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData, Mat)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				Why = "65558 has no CannedData slot";
				return false;
			}

			char* Base = Mat.KeySpace;
			unsigned int Size = Mat.Size;
			if (Base == nullptr || Size < sizeof(unsigned int) * 4) {
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				Why = "65558 CannedData too small";
				return false;
			}

			unsigned int RawNumber = *(unsigned int*)Base;
			if ((RawNumber & 0x80000000u) == 0) {
				// 非 v2 流：拒绝写入（宁可失败也不把登记表写坏）。
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				Why = "65558 stream is not v2 (no 0x80000000 flag)";
				return false;
			}
			unsigned int Count = RawNumber & 0x7FFFFFFFu;

			// 幂等探测：已含该登记项则跳过。
			Element EntrySI;
			MakeSI(EntryUInt, EntrySI);
			{
				unsigned int Off = sizeof(unsigned int) * 4;
				for (unsigned int I = 0; I < Count; I++) {
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int SL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int);
					if (Off + SL > Size) break;
					if (SL == EntrySI.Size &&
						memcmp(Base + Off, EntrySI.KeySpace, SL) == 0) {
						ReleaseElementFunction(EmptyElement, EntrySI);
						ZeroElementFunction(EmptyElement, Mat);
						ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
						Why = "already registered";
						return true;
					}
					Off += SL;
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int RL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int) + RL;
				}
			}

			// 新流 = 原流 + 追加项（登记数 +1，版本位保留）。
			unsigned int Add = sizeof(unsigned int) * 2 + EntrySI.Size + (unsigned int)Record.size();
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Size + Add;
			Element NewMat;
			ResizeElementFunction(U, NewMat);
			ReleaseElementFunction(EmptyElement, U);

			memcpy_s(NewMat.KeySpace, NewMat.Size, Base, Size);
			*(unsigned int*)NewMat.KeySpace = (Count + 1) | 0x80000000u;
			char* Cur = NewMat.KeySpace + Size;
			*(unsigned int*)Cur = EntrySI.Size;
			Cur += sizeof(unsigned int);
			memcpy_s(Cur, EntrySI.Size, EntrySI.KeySpace, EntrySI.Size);
			Cur += EntrySI.Size;
			*(unsigned int*)Cur = (unsigned int)Record.size();
			Cur += sizeof(unsigned int);
			if (!Record.empty()) {
				memcpy_s(Cur, Record.size(), Record.data(), Record.size());
			}
			ReleaseElementFunction(EmptyElement, EntrySI);
			ZeroElementFunction(EmptyElement, Mat);

			ObjectPutSlot(Obj, IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData, NewMat);
			bool Ok = WriteObjectFile(DictPath, Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			if (!Ok) {
				Why = "write 65558 failed";
			}
			return Ok;
		}

		// 字典登记项探测：1 = 已含该项，0 = 未含，-1 = 读不到流/非 v2 流。
		// 只读判定，供幂等探测与追加路径共用。
		int DictEntryState(const std::string& DictPath, unsigned int EntryUInt)
		{
			Element Obj;
			if (!ReadObjectFile(DictPath, Obj)) return -1;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (!ObjectReadSlot(Obj, IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData, Mat)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return -1;
			}
			char* Base = Mat.KeySpace;
			unsigned int Size = Mat.Size;
			int Result = -1;
			if (Base != nullptr && Size >= sizeof(unsigned int) * 4 &&
				(*(unsigned int*)Base & 0x80000000u) != 0) {
				Result = 0;
				unsigned int Count = *(unsigned int*)Base & 0x7FFFFFFFu;
				Element EntrySI;
				MakeSI(EntryUInt, EntrySI);
				unsigned int Off = sizeof(unsigned int) * 4;
				for (unsigned int I = 0; I < Count; I++) {
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int SL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int);
					if (Off + SL > Size) break;
					if (SL == EntrySI.Size &&
						memcmp(Base + Off, EntrySI.KeySpace, SL) == 0) {
						Result = 1;
						break;
					}
					Off += SL;
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int RL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int) + RL;
				}
				ReleaseElementFunction(EmptyElement, EntrySI);
			}
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			return Result;
		}

		// 内核 ISID(65539)/首页(65537) 末区间尾推进到 Target：
		// 末元素即末区间端点；已是 Target 或更后则不改写（防回缩）。
		bool ExtendKernelSectionEnd(const std::string& Path, unsigned int Target)
		{
			const unsigned int KQ_CannedData = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData;

			Element Obj;
			if (!ReadObjectFile(Path, Obj)) return false;

			Element Mat;
			ZeroElementFunction(EmptyElement, Mat);
			if (!ObjectReadSlot(Obj, KQ_CannedData, Mat)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}

			Element NewEndSI;
			MakeSI(Target, NewEndSI);

			char* Cur = Mat.KeySpace + sizeof(unsigned int);
			char* Last = Cur;
			while (Cur + sizeof(unsigned int) <= Mat.KeySpace + Mat.Size) {
				Last = Cur;
				unsigned int S = *(unsigned int*)Cur;
				if (Cur + sizeof(unsigned int) + S > Mat.KeySpace + Mat.Size) break;
				Cur += sizeof(unsigned int) + S;
			}

			bool NeedChange = true;
			if (Last != Mat.KeySpace + sizeof(unsigned int) &&
				*(unsigned int*)Last == NewEndSI.Size) {
				Element LastView;
				Element LastUInt;
				NewUIntElementFunction(EmptyElement, LastUInt);
				LastView.Size = *(unsigned int*)Last;
				LastView.KeySpace = Last + sizeof(unsigned int);
				SuperIndexToUIntFunction(LastView, LastUInt);
				unsigned int LastU = GetUIntElement(LastUInt);
				ZeroElementFunction(EmptyElement, LastView);
				ReleaseElementFunction(EmptyElement, LastUInt);
				if (LastU >= Target) {
					NeedChange = false;
				}
			}

			if (!NeedChange) {
				ReleaseElementFunction(EmptyElement, NewEndSI);
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return true;
			}

			if (Last == Mat.KeySpace + sizeof(unsigned int) ||
				*(unsigned int*)Last != NewEndSI.Size) {
				// 端点编码长度与目标不一致：不做就地改写（避免流损坏）。
				ReleaseElementFunction(EmptyElement, NewEndSI);
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				return false;
			}

			memcpy_s(Last + sizeof(unsigned int), NewEndSI.Size,
				NewEndSI.KeySpace, NewEndSI.Size);
			ReleaseElementFunction(EmptyElement, NewEndSI);

			Element MatCopy;
			CopyElementFunction(Mat, MatCopy);
			ZeroElementFunction(EmptyElement, Mat);
			ObjectPutSlot(Obj, KQ_CannedData, MatCopy);
			bool Ok = WriteObjectFile(Path, Obj);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			return Ok;
		}

		// 写合并单文件 merged.txt：逐对象 [E{对象SI}][E{序偶数} + {E{质性} E{质料}}*N]。
		bool WriteMergedFile(const std::string& Path,
			const std::vector<unsigned int>& SIs,
			const std::vector<Element>& Objects)
		{
			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
			FS.open(Path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
			if (!FS.is_open()) {
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			bool Ok = true;
			for (size_t I = 0; I < SIs.size(); I++) {
				Element SI;
				MakeSI(SIs[I], SI);
				Element Rec;
				NewOrderedPairFunction(EmptyElement, Rec);
				GetEleOrder(Rec, 0) |= SI;
				GetEleOrder(Rec, 1) |= Objects[I];
				try {
					FstreamWriteIntentionalityObjectSuperIndexFunction(Rec, Fstream);
				}
				catch (Element&) {
					Ok = false;
				}
				ReleaseElementFunction(EmptyElement, Rec);
				ReleaseElementFunction(EmptyElement, SI);
				if (!Ok) break;
			}
			FS.close();
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return Ok;
		}
	}

	bool ImGuiCoreGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		using namespace ImGuiCoreIntentionalitySuperIndex;
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\ImGuiCore_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		// ===== 0. 幂等探测 =====
		// 六对象文件齐备（可读且非空）+ merged.txt 存在 + 字典已含 66176
		// → 视为已完整生成，直接返回成功、不重写任何文件。
		// 判据取「最后一步的产物」（字典登记项）——它缺失则此前一切产物一律重建，
		// 与 Constant/Workshop 生成器的幂等约定一致。
		{
			// 必须覆盖**全部六个**基础对象（+0..+5）。
			// 早期写成 I < 5 漏了 +5 = MapTable（3473413），导致
			// 「MapTable 缺失 + 字典已登记」时误判已齐、拒绝重建，
			// 表现为：dll 明明导出了新原语，imgui.probe 里却 found=0
			// ——因为符号表实例从来没被重写过。
			bool LibOk = true;
			for (unsigned int I = 0; I <= 5; I++) {
				const std::string P = LibFolder + std::to_string(ISIOffset + I) + ".txt";
				Element Obj;
				if (!ReadObjectFile(P, Obj)) {
					LibOk = false;
					break;
				}
				bool NonEmpty = GetEleOrderSize(GetEleOrder(Obj, 0)) != 0;
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				if (!NonEmpty) {
					LibOk = false;
					break;
				}
			}
			if (LibOk &&
				GetFileAttributesA((LibFolder + "merged.txt").c_str()) != INVALID_FILE_ATTRIBUTES &&
				DictEntryState(DictPath, EntrySI) == 1) {
				std::cout << "ImGuiCore: already generated and registered; skipped.\n";
				return true;
			}
		}

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "ImGuiCore: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		Element U;
		NewUIntElementFunction(EmptyElement, U);

		// 六个对象在写出时按顺序收集，最后统一写 merged.txt。
		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		// ===== 1. +0 ISIMI（管理者）：CannedData = [页数=1][u32 size][SI(首页)] =====
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element PageSI;
			MakeSI(ISIOffset + One_SuperIndex, PageSI);
			GetUIntElement(U) = sizeof(unsigned int) * 2 + PageSI.Size;
			Element Mat;
			ResizeElementFunction(U, Mat);
			*(unsigned int*)Mat.KeySpace = 1;
			*(unsigned int*)(Mat.KeySpace + sizeof(unsigned int)) = PageSI.Size;
			memcpy_s(Mat.KeySpace + sizeof(unsigned int) * 2, PageSI.Size,
				PageSI.KeySpace, PageSI.Size);
			ReleaseElementFunction(EmptyElement, PageSI);
			ObjectAddPair(Obj, Quality, Mat);

			Element Name;
			MakeGBKStream(L"ImGui核心知识库管理者", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);
			ReleaseElementFunction(EmptyElement, ShowQ);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + ISIMI) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + ISIMI);
			MergedObjs.push_back(Obj);
			ReleaseElementFunction(EmptyElement, Quality);
		}

		// ===== 2. +1 第一存储页：CannedData = [count=1][u32 size][SI(页)][{SI(+0),SI(+63)}] =====
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);

			Element PageSI, BeginSI, EndSI;
			MakeSI(ISIOffset + One_SuperIndex, PageSI);
			MakeSI(ISIOffset + ObjectBegin, BeginSI);
			MakeSI(ISIOffset + ObjectEnd, EndSI);
			GetUIntElement(U) = sizeof(unsigned int) +
				(sizeof(unsigned int) + PageSI.Size) +
				(sizeof(unsigned int) + BeginSI.Size) * 2;
			Element Mat;
			ResizeElementFunction(U, Mat);
			char* Cur = Mat.KeySpace;
			*(unsigned int*)Cur = 1; Cur += sizeof(unsigned int);
			*(unsigned int*)Cur = PageSI.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, PageSI.Size, PageSI.KeySpace, PageSI.Size); Cur += PageSI.Size;
			*(unsigned int*)Cur = BeginSI.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
			*(unsigned int*)Cur = EndSI.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
			ReleaseElementFunction(EmptyElement, PageSI);
			ReleaseElementFunction(EmptyElement, BeginSI);
			ReleaseElementFunction(EmptyElement, EndSI);
			ObjectAddPair(Obj, Quality, Mat);
			ReleaseElementFunction(EmptyElement, Quality);

			Element Name;
			MakeGBKStream(L"ImGui核心知识库第一存储页", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);
			ReleaseElementFunction(EmptyElement, ShowQ);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + One_SuperIndex) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + One_SuperIndex);
			MergedObjs.push_back(Obj);
		}

		// ===== 3. +2 包含信息（CannedData 对象本体）：空对象 + ShowStream 名 =====
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element Name;
			MakeGBKStream(L"ImGui核心知识库包含信息", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);
			ReleaseElementFunction(EmptyElement, ShowQ);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + CannedData) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + CannedData);
			MergedObjs.push_back(Obj);
		}

		// ===== 4. +3 SIIDI（意向性管理者字典）：CannedData = [区间数=1][{SI(+0),SI(+63)}] =====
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
			*(unsigned int*)Cur = 1; Cur += sizeof(unsigned int);
			*(unsigned int*)Cur = BeginSI.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
			*(unsigned int*)Cur = EndSI.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
			ReleaseElementFunction(EmptyElement, BeginSI);
			ReleaseElementFunction(EmptyElement, EndSI);
			ObjectAddPair(Obj, Quality, Mat);
			ReleaseElementFunction(EmptyElement, Quality);

			Element Name;
			MakeGBKStream(L"ImGui核心知识库意向性管理者字典", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);
			ReleaseElementFunction(EmptyElement, ShowQ);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + SIIDI) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + SIIDI);
			MergedObjs.push_back(Obj);
		}

		// ===== 5. +4 基础信息实例：E_Belong_S→CoreKRSBaseInformation、
		//         CoreKRSMapTable→MapTable、ShowStream→名 =====
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			Element Q, V;
			MakeSI(ISIOffset + E_Belong_S, Q);
			MakeSI(ISIOffset + CoreKRSBaseInformation, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);

			MakeSI(ISIOffset + CoreKRSMapTable, Q);
			MakeSI(ISIOffset + MapTable, V);
			ObjectAddPair(Obj, Q, V);
			ReleaseElementFunction(EmptyElement, Q);

			Element Name;
			MakeGBKStream(L"ImGui核心知识库基础信息", Name);
			MakeSI(ISIOffset + ShowStream, Q);
			ObjectAddPair(Obj, Q, Name);
			ReleaseElementFunction(EmptyElement, Q);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + BaseInformation) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + BaseInformation);
			MergedObjs.push_back(Obj);
		}

		// ===== 6. +5 MapTable：CannedData = DllElementManager 清单 =====
		// [u32 项数]{[u32 名长][名含 NUL][u32 类型码=2]}×N
		// 名与 DLL 导出符号一一对应（内核按名 GetProcAddress 取 Map*）。
		{
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			// 符号表须与 DLL 实际导出的 Map **完全一致**：内核按名
			// GetProcAddress 装配，表里没列的符号即使 dll 导出了也无法按名调用。
			// 期三新增 16 条原语时必须同步扩这张表（漏掉的表现是
			// imgui.probe 里对应名字 found=0，而 dll 的 dumpbin 明明有）。
			const char* Names[] = {
				"ImGuiCoreVersion",
				"ImGuiInit",
				"ImGuiDestroy",
				"ImGuiIsValid",
				"ImGuiNewFrame",
				"ImGuiRender",
				// ===== 期三新增（窗口 / 控件 / 布局 / 帧统计）=====
				"ImGuiBegin",
				"ImGuiEnd",
				"ImGuiSetNextSize",
				"ImGuiText",
				"ImGuiTextFmt",
				"ImGuiButton",
				"ImGuiInputText",
				"ImGuiCheckbox",
				"ImGuiSliderInt",
				"ImGuiSliderFloat",
				"ImGuiSeparator",
				"ImGuiSameLine",
				"ImGuiIndent",
				"ImGuiTree",
				"ImGuiTreePop",
				"ImGuiFrameStats",
				// ===== 期九新增（输入注入：控件交互闭环）=====
				"ImGuiInjectMouse",
				"ImGuiInjectChar",
				"ImGuiInjectClick",
				"ImGuiInjectRelease",
			};
			constexpr unsigned int EntryNumber = sizeof(Names) / sizeof(Names[0]);
			constexpr unsigned int Map_Type = 2;

			unsigned int StreamLength = sizeof(unsigned int);
			for (unsigned int I = 0; I < EntryNumber; I++) {
				StreamLength += sizeof(unsigned int) * 2 + (unsigned int)strlen(Names[I]) + 1;
			}
			GetUIntElement(U) = StreamLength;
			Element Mat;
			ResizeElementFunction(U, Mat);
			*(unsigned int*)Mat.KeySpace = EntryNumber;
			char* Cur = Mat.KeySpace + sizeof(unsigned int);
			for (unsigned int I = 0; I < EntryNumber; I++) {
				unsigned int NameSize = (unsigned int)strlen(Names[I]) + 1;
				*(unsigned int*)Cur = NameSize; Cur += sizeof(unsigned int);
				memcpy_s(Cur, NameSize, Names[I], NameSize); Cur += NameSize;
				*(unsigned int*)Cur = Map_Type; Cur += sizeof(unsigned int);
			}

			Element Quality;
			MakeSI(ISIOffset + CannedData, Quality);
			ObjectAddPair(Obj, Quality, Mat);
			ReleaseElementFunction(EmptyElement, Quality);

			Element Name;
			MakeGBKStream(L"ImGui核心知识库通用映射符号表", Name);
			Element ShowQ;
			MakeSI(ISIOffset + ShowStream, ShowQ);
			ObjectAddPair(Obj, ShowQ, Name);
			ReleaseElementFunction(EmptyElement, ShowQ);

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + MapTable) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				return false;
			}
			MergedSIs.push_back(ISIOffset + MapTable);
			MergedObjs.push_back(Obj);
		}

		std::cout << "ImGuiCore: six base objects written to " << LibFolder << "\n";

		// ===== 7. 合并单文件 merged.txt（挂载路径）=====
		// 登记项相对地址指向它、字典 SI 指向 +3；挂载时按记录直接注入语境，
		// 不需要逐文件读盘。六个对象按其 SI 升序写入。
		if (!WriteMergedFile(LibFolder + "merged.txt", MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			ReleaseElementFunction(EmptyElement, U);
			std::cout << "ImGuiCore: merged.txt write failed\n";
			return false;
		}
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		std::cout << "ImGuiCore: merged.txt written (" << MergedSIs.size() << " records)\n";

		// ===== 8. 内核侧：ISID(65539)/首页(65537) 末区间尾 → 66176 =====
		if (!ExtendKernelSectionEnd(KernelFolder + "65539.txt", EntrySI)) {
			ReleaseElementFunction(EmptyElement, U);
			std::cout << "ImGuiCore: extend 65539 end failed\n";
			return false;
		}
		if (!ExtendKernelSectionEnd(KernelFolder + "65537.txt", EntrySI)) {
			ReleaseElementFunction(EmptyElement, U);
			std::cout << "ImGuiCore: extend 65537 end failed\n";
			return false;
		}
		std::cout << "ImGuiCore: kernel ISID/first-page end -> "
			<< EntrySI << "\n";

		// ===== 9. 内核字典 65558：追加登记项 66176（KRIR 记录，v2 流）=====
		// 放最后：探测到字典已含该项 = 此前各步均已成功完成。
		{
			Element Name;
			MakeGBKStream(L"ImGui核心知识库", Name);
			std::string NameS(Name.KeySpace, Name.Size);
			ReleaseElementFunction(EmptyElement, Name);

			Element DictSI;
			MakeSI(ISIOffset + SIIDI, DictSI);
			std::string DictSIS(DictSI.KeySpace, DictSI.Size);
			ReleaseElementFunction(EmptyElement, DictSI);

			std::string Record("KRIR", 4);
			Record.push_back((char)1);	// 版本
			Record.push_back((char)0);	// 标志
			unsigned short Fields = 0;
			Record.append(2, '\0');		// 字段数占位，构建后回填

			std::string Body;
			RecordField(Body, KRIR_Name, NameS);
			RecordField(Body, KRIR_Folder, std::string("..\\..\\KRS\\ImGuiCore_KRS") + '\0');
			RecordField(Body, KRIR_Relative, std::string("merged.txt") + '\0');
			RecordField(Body, KRIR_DictSI, DictSIS);
			// DLL：Debug|x64 产物（与 Constant/Service/Math 的登记同款相对路径）。
			RecordField(Body, KRIR_Dll, std::string("..\\..\\x64\\Debug\\ImGuiCore_Base.dll") + '\0');
			// 依赖：Bootstrap(65595) + Workshop(65633)（设计方案 A 的 DependOrder）。
			RecordField(Body, KRIR_Depend, BuildDependStream({ 65595, 65633 }));
			for (size_t Off = 0; Off + 5 <= Body.size();) {
				unsigned int L = *(unsigned int*)(Body.data() + Off + 1);
				Fields++;
				Off += 5 + L;
			}
			Record.append(Body);
			*(unsigned short*)(Record.data() + 6) = Fields;

			std::string Why;
			if (!AppendDictEntryV2(DictPath, EntrySI, Record, Why)) {
				ReleaseElementFunction(EmptyElement, U);
				std::cout << "ImGuiCore: dict append failed: " << Why << "\n";
				return false;
			}
			std::cout << "ImGuiCore: dict entry " << EntrySI << " -> "
				<< (Why.empty() ? "appended" : Why) << " (record "
				<< Record.size() << "B)\n";
		}

		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	Map ImGuiCoreGenerateKRSData(&NullElementSet, &NullElementSet,
		ImGuiCoreGenerateKRSDataFunction);
}