#pragma once
// 知识库生成器公共设施——零轮询机三库共用。
//
// 出处：本文件的助手函数与 ImGuiCore_Base/h.cpp/ImGuiCoreKRSData.cpp 中
// 已验证落地的一套逐字同构（六基础对象 + merged.txt + KRIR v2 登记项）。
// 提取为共享头是为了避免三库各抄一份、后续修一处漏两处。
//
// 使用前提：调用方 cwd = x64\Release（..\.. 即仓库根）。
// 文件编码约束：源码带 UTF-8 BOM + CRLF，否则 MSVC 按 GBK 误读中文注释。

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"

#include<Windows.h>
#include<cstring>
#include<fstream>
#include<string>
#include<vector>

namespace Q_A {
	namespace KrsGen {

		// ===== 元素构造小助手 =====
		inline void MakeSI(unsigned int Value, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Value;
			UIntToSuperIndexFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
		}

		inline void MakeStream(const char* Text, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)strlen(Text) + 1;
			ResizeElementFunction(U, Out);
			memcpy_s(Out.KeySpace, Out.Size, Text, Out.Size);
			ReleaseElementFunction(EmptyElement, U);
		}

		inline void MakeRawBytes(const void* Data, unsigned int Len, Element& Out)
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

		// UTF-16 → GBK(代码页 936) 名流（含 NUL）。CP936 宏已从新 SDK 移除。
		inline void MakeGBKStream(const wchar_t* Text, Element& Out)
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

		inline void MakeUIntPair(unsigned int V, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = V;
			UIntNewElementOrderFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
		}

		// 对象加序偶：Add 质性槽 → Select 位序 → Put 质料（质料所有权移交）。
		inline void ObjectAddPair(Element& Object, Element& Quality, Element& Material)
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

		// 便利封装：按质性 UInt 与质料元素加槽。
		inline void ObjectAddPairUInt(Element& Object, unsigned int QualityUInt, Element& Material)
		{
			Element Q;
			MakeSI(QualityUInt, Q);
			ObjectAddPair(Object, Q, Material);
			ReleaseElementFunction(EmptyElement, Q);
		}

		inline bool WriteObjectFile(const std::string& Path, Element& Object)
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

		inline bool ReadObjectFile(const std::string& Path, Element& Object)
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

		// 取对象指定质性槽的质料（读视图，调用方负责 Zero）。
		inline bool ObjectReadSlot(Element& Object, unsigned int QualityUInt, Element& Material)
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
		inline void ObjectPutSlot(Element& Object, unsigned int QualityUInt, Element& Material)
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

		// ===== KRIR 记录（与 Fast_CMD 的 CoreKRSBuildEntryRecord 逐字节兼容）=====
		// 'K''R''I''R' | u8 版本=1 | u8 标志=0 | u16 字段数 | 字段*
		// 字段 := u8 标签 | u32 长度 | 载荷
		//   0x01 名(GBK含NUL)  0x02 文件夹  0x03 相对地址  0x04 字典对象SI
		//   0x05 Dll地址      0x06 依赖流([u32 n]{u32 长, SI 字节}*)
		constexpr unsigned char KRIR_Name = 0x01;
		constexpr unsigned char KRIR_Folder = 0x02;
		constexpr unsigned char KRIR_Relative = 0x03;
		constexpr unsigned char KRIR_DictSI = 0x04;
		constexpr unsigned char KRIR_Dll = 0x05;
		constexpr unsigned char KRIR_Depend = 0x06;

		inline void RecordField(std::string& Out, unsigned char Tag, const std::string& Payload)
		{
			if (Payload.empty()) return;
			unsigned int Len = (unsigned int)Payload.size();
			Out.push_back((char)Tag);
			Out.append((char*)&Len, sizeof(unsigned int));
			Out.append(Payload);
		}

		inline std::string BuildDependStream(const std::vector<unsigned int>& Depends)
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
		// v2 流： [u32 登记数|0x80000000][u32 页容量][u32 扩容量][u32 保留容量]
		//         逐项 [u32 SI 长, SI][u32 记录长, 记录]
		// 旧生成器写 v0 布局（无版本位/无三元组/无记录槽）会把三元组当第一项
		// 的长度和内容、后续全部错位——这是必须避开的坑，故非 v2 直接拒写。
		inline bool AppendDictEntryV2(const std::string& DictPath, unsigned int EntryUInt,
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
				ZeroElementFunction(EmptyElement, Mat);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				Why = "65558 stream is not v2 (no 0x80000000 flag)";
				return false;
			}
			unsigned int Count = RawNumber & 0x7FFFFFFFu;

			Element EntrySI;
			MakeSI(EntryUInt, EntrySI);
			// 已登记则**原地替换**，而不是直接跳过。
			// 原来这里 return true 不更新，导致「改了依赖或 DLL 路径后重新生成」
			// 永远不生效 —— 旧记录被原样保留，表现为「已注册」但内容是旧的。
			// 本轮实证：Monitor 的依赖从 4 改 3 后重生成，记录毫发未变。
			unsigned int ReplaceOff = UINT_MAX;	// 旧记录起始（指向 SL 字段）
			unsigned int ReplaceLen = 0;		// 旧记录总长（SL + si + RL + rec）
			{
				unsigned int Off = sizeof(unsigned int) * 4;
				for (unsigned int I = 0; I < Count; I++) {
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int RecStart = Off;
					unsigned int SL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int);
					if (Off + SL > Size) break;
					bool Hit = (SL == EntrySI.Size &&
						memcmp(Base + Off, EntrySI.KeySpace, SL) == 0);
					Off += SL;
					if (Off + sizeof(unsigned int) > Size) break;
					unsigned int RL = *(unsigned int*)(Base + Off);
					Off += sizeof(unsigned int) + RL;
					if (Hit) {
						ReplaceOff = RecStart;
						ReplaceLen = Off - RecStart;
						break;
					}
				}
			}

			if (ReplaceOff != UINT_MAX) {
				// 重建：前段 + 新记录 + 后段，计数不变。
				std::string NewRec;
				NewRec.append((const char*)&EntrySI.Size, sizeof(unsigned int));
				NewRec.append(EntrySI.KeySpace, EntrySI.Size);
				unsigned int RecLen = (unsigned int)Record.size();
				NewRec.append((const char*)&RecLen, sizeof(unsigned int));
				NewRec.append(Record);

				unsigned int NewSize = Size - ReplaceLen + (unsigned int)NewRec.size();
				Element NU2;
				NewUIntElementFunction(EmptyElement, NU2);
				GetUIntElement(NU2) = NewSize;
				Element NewMat2;
				ResizeElementFunction(NU2, NewMat2);
				ReleaseElementFunction(EmptyElement, NU2);

				memcpy_s(NewMat2.KeySpace, NewSize, Base, ReplaceOff);
				memcpy_s(NewMat2.KeySpace + ReplaceOff, NewSize - ReplaceOff,
					NewRec.data(), NewRec.size());
				unsigned int TailOff = ReplaceOff + ReplaceLen;
				memcpy_s(NewMat2.KeySpace + ReplaceOff + NewRec.size(),
					NewSize - ReplaceOff - (unsigned int)NewRec.size(),
					Base + TailOff, Size - TailOff);
				// 计数不变，但需重写顶部标志位（Count | 0x80000000）
				*(unsigned int*)NewMat2.KeySpace = Count | 0x80000000u;

				ReleaseElementFunction(EmptyElement, EntrySI);
				ZeroElementFunction(EmptyElement, Mat);
				ObjectPutSlot(Obj, IntentionalitySuperIndex::ISIOffset +
					IntentionalitySuperIndex::CannedData, NewMat2);
				bool Replaced = WriteObjectFile(DictPath, Obj);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				if (!Replaced) { Why = "rewrite 65558 failed"; return false; }
				Why = "replaced";
				return true;
			}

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

		// 1 = 已含该项，0 = 未含，-1 = 读不到流/非 v2 流。
		inline int DictEntryState(const std::string& DictPath, unsigned int EntryUInt)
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

		// 内核 ISID(65539)/首页(65537) 末区间尾推进到 Target。
		// 末元素即末区间端点；已是 Target 或更后则不改写（防回缩）。
		inline bool ExtendKernelSectionEnd(const std::string& Path, unsigned int Target)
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
		inline bool WriteMergedFile(const std::string& Path,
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

		// ===== 六基础对象骨架 =====
		// 各库对象码镜像内核 ISIMI/One_SuperIndex/CannedData/SIIDI/ShowStream/
		// BaseInformation/MapTable 布局，故入参统一为「对象码 + 名」。
		struct SixObjectLayout {
			unsigned int ISIOffset;
			unsigned int ISIMI;
			unsigned int One_SuperIndex;
			unsigned int CannedData;
			unsigned int SIIDI;
			unsigned int ShowStream;
			unsigned int BaseInformation;
			unsigned int MapTable;
			unsigned int E_Belong_S;
			unsigned int CoreKRSMapTable;
			unsigned int CoreKRSBaseInformation;
			unsigned int ObjectBegin;
			unsigned int ObjectEnd;
		};

		// 生成六对象并写盘 + 收集进 merged 缓冲。
		// SymbolNames == nullptr 表示本库无 DLL：符号表写成空表（项数 0），
		// CoreKRSBridgeKRSMaps 对空表幂等跳过（不报错）。
		inline bool BuildSixObjects(const SixObjectLayout& L,
			const std::string& LibFolder,
			const wchar_t* NameIMSI, const wchar_t* NamePage, const wchar_t* NameCanned,
			const wchar_t* NameSIIDI, const wchar_t* NameBaseInfo, const wchar_t* NameMapTable,
			const char* const* SymbolNames, unsigned int SymbolNumber,
			std::vector<unsigned int>& MergedSIs, std::vector<Element>& MergedObjs)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			auto Cleanup = [&U]() { ReleaseElementFunction(EmptyElement, U); };
			auto PushDone = [&](unsigned int Code, Element& Obj) {
				MergedSIs.push_back(L.ISIOffset + Code);
				MergedObjs.push_back(Obj);
				return true;
			};

			// ===== +0 ISIMI：CannedData = [页数=1][u32 size][SI(+1)] =====
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				Element PageSI;
				MakeSI(L.ISIOffset + L.One_SuperIndex, PageSI);
				GetUIntElement(U) = sizeof(unsigned int) * 2 + PageSI.Size;
				Element Mat;
				ResizeElementFunction(U, Mat);
				*(unsigned int*)Mat.KeySpace = 1;
				*(unsigned int*)(Mat.KeySpace + sizeof(unsigned int)) = PageSI.Size;
				memcpy_s(Mat.KeySpace + sizeof(unsigned int) * 2, PageSI.Size,
					PageSI.KeySpace, PageSI.Size);
				ReleaseElementFunction(EmptyElement, PageSI);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.CannedData, Mat);

				Element Name;
				MakeGBKStream(NameIMSI, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.ISIMI) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.ISIMI, Obj);
			}

			// ===== +1 第一存储页：CannedData = [count=1]{SI(页)}{SI(Begin),SI(End)} =====
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				Element PageSI, BeginSI, EndSI;
				MakeSI(L.ISIOffset + L.One_SuperIndex, PageSI);
				MakeSI(L.ISIOffset + L.ObjectBegin, BeginSI);
				MakeSI(L.ISIOffset + L.ObjectEnd, EndSI);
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
				ObjectAddPairUInt(Obj, L.ISIOffset + L.CannedData, Mat);

				Element Name;
				MakeGBKStream(NamePage, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.One_SuperIndex) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.One_SuperIndex, Obj);
			}

			// ===== +2 包含信息对象本体：仅 ShowStream =====
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				Element Name;
				MakeGBKStream(NameCanned, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.CannedData) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.CannedData, Obj);
			}

			// ===== +3 SIIDI：CannedData = [区间数=1]{SI(Begin),SI(End)} =====
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				Element BeginSI, EndSI;
				MakeSI(L.ISIOffset + L.ObjectBegin, BeginSI);
				MakeSI(L.ISIOffset + L.ObjectEnd, EndSI);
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
				ObjectAddPairUInt(Obj, L.ISIOffset + L.CannedData, Mat);

				Element Name;
				MakeGBKStream(NameSIIDI, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.SIIDI) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.SIIDI, Obj);
			}

			// ===== +4 基础信息实例：E_Belong_S→类型、CoreKRSMapTable→MapTable、名 =====
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				Element V;
				MakeSI(L.ISIOffset + L.CoreKRSBaseInformation, V);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.E_Belong_S, V);

				MakeSI(L.ISIOffset + L.MapTable, V);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.CoreKRSMapTable, V);

				Element Name;
				MakeGBKStream(NameBaseInfo, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.BaseInformation) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.BaseInformation, Obj);
			}

			// ===== +5 MapTable：DllElementManager 清单 =====
			// [u32 项数]{[u32 名长][名含 NUL][u32 类型码=2]}×N
			// 名须与 DLL 导出符号一一对应；本库无 DLL 时 Number=0。
			{
				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);

				constexpr unsigned int Map_Type = 2;
				unsigned int StreamLength = sizeof(unsigned int);
				for (unsigned int I = 0; I < SymbolNumber; I++) {
					StreamLength += sizeof(unsigned int) * 2 + (unsigned int)strlen(SymbolNames[I]) + 1;
				}
				GetUIntElement(U) = StreamLength;
				Element Mat;
				ResizeElementFunction(U, Mat);
				*(unsigned int*)Mat.KeySpace = SymbolNumber;
				char* Cur = Mat.KeySpace + sizeof(unsigned int);
				for (unsigned int I = 0; I < SymbolNumber; I++) {
					unsigned int NameSize = (unsigned int)strlen(SymbolNames[I]) + 1;
					*(unsigned int*)Cur = NameSize; Cur += sizeof(unsigned int);
					memcpy_s(Cur, NameSize, SymbolNames[I], NameSize); Cur += NameSize;
					*(unsigned int*)Cur = Map_Type; Cur += sizeof(unsigned int);
				}
				ObjectAddPairUInt(Obj, L.ISIOffset + L.CannedData, Mat);

				Element Name;
				MakeGBKStream(NameMapTable, Name);
				ObjectAddPairUInt(Obj, L.ISIOffset + L.ShowStream, Name);

				if (!WriteObjectFile(LibFolder + std::to_string(L.ISIOffset + L.MapTable) + ".txt", Obj)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
					Cleanup();
					return false;
				}
				PushDone(L.MapTable, Obj);
			}

			Cleanup();
			return true;
		}

		// 六对象齐备 + merged.txt 存在 + 字典已登记 → 视为已完整生成。
		// 判据取「最后一步的产物」（字典登记项），它缺失则此前产物一律重建。
		inline bool AlreadyGenerated(const SixObjectLayout& L, const std::string& LibFolder,
			const std::string& DictPath, unsigned int EntrySI, bool& SixOk)
		{
			SixOk = true;
			for (unsigned int I = 0; I <= 5; I++) {
				const std::string P = LibFolder + std::to_string(L.ISIOffset + I) + ".txt";
				Element Obj;
				if (!ReadObjectFile(P, Obj)) { SixOk = false; break; }
				bool NonEmpty = GetEleOrderSize(GetEleOrder(Obj, 0)) != 0;
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				if (!NonEmpty) { SixOk = false; break; }
			}
			if (!SixOk) return false;
			if (GetFileAttributesA((LibFolder + "merged.txt").c_str()) == INVALID_FILE_ATTRIBUTES) return false;
			return DictEntryState(DictPath, EntrySI) == 1;
		}

		// 写 merged.txt + 推进内核端点 + 追加登记项（尾部三步，三库共用）。
		inline bool FinishRegistration(const SixObjectLayout& L,
			const std::string& LibFolder, const std::string& KernelFolder,
			unsigned int EntrySI, const wchar_t* LibName, const std::string& DllRelative,
			const std::vector<unsigned int>& Depends,
			const std::vector<unsigned int>& MergedSIs, std::vector<Element>& MergedObjs,
			std::string& Why)
		{
			const std::string DictPath = KernelFolder + "65558.txt";

			if (!WriteMergedFile(LibFolder + "merged.txt", MergedSIs, MergedObjs)) {
				Why = "merged.txt write failed";
				return false;
			}
			if (!ExtendKernelSectionEnd(KernelFolder + "65539.txt", EntrySI)) {
				Why = "extend 65539 end failed";
				return false;
			}
			if (!ExtendKernelSectionEnd(KernelFolder + "65537.txt", EntrySI)) {
				Why = "extend 65537 end failed";
				return false;
			}

			Element Name;
			MakeGBKStream(LibName, Name);
			std::string NameS(Name.KeySpace, Name.Size);
			ReleaseElementFunction(EmptyElement, Name);

			Element DictSI;
			MakeSI(L.ISIOffset + L.SIIDI, DictSI);
			std::string DictSIS(DictSI.KeySpace, DictSI.Size);
			ReleaseElementFunction(EmptyElement, DictSI);

			std::string Record("KRIR", 4);
			Record.push_back((char)1);
			Record.push_back((char)0);
			Record.append(2, '\0');

			std::string Body;
			RecordField(Body, KRIR_Name, NameS);
			RecordField(Body, KRIR_Folder, LibFolder + '\0');
			RecordField(Body, KRIR_Relative, std::string("merged.txt") + '\0');
			RecordField(Body, KRIR_DictSI, DictSIS);
			if (!DllRelative.empty()) {
				RecordField(Body, KRIR_Dll, DllRelative + '\0');
			}
			RecordField(Body, KRIR_Depend, BuildDependStream(Depends));
			unsigned short Fields = 0;
			for (size_t Off = 0; Off + 5 <= Body.size();) {
				unsigned int Len = *(unsigned int*)(Body.data() + Off + 1);
				Fields++;
				Off += 5 + Len;
			}
			Record.append(Body);
			*(unsigned short*)(Record.data() + 6) = Fields;

			return AppendDictEntryV2(DictPath, EntrySI, Record, Why);
		}
	}
}