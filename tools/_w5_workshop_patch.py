# -*- coding: utf-8 -*-
# W5：Workshop_Base 四个新原语（编译/归档/路由登记/建库）补丁。
import io
p = 'Workshop_Base/h.cpp/Workshop.cpp'
s = io.open(p, encoding='utf-8-sig').read()

BS = chr(92)          # \
DQ = chr(92) * 2      # \\（C++ 转义反斜杠，两字符）

old_inc = '''#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"I_O/h.cpp/All_I_O.h"

#include<cstring>'''
new_inc = '''#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<cstdio>
#include<cstring>'''
assert old_inc in s
s = s.replace(old_inc, new_inc)

i0 = s.rindex('extern "C" {')

P = '..' + DQ + '..' + DQ + 'KRS' + DQ + 'Service_KRS' + DQ + '524335.txt'
w5 = '''	WsDetail::WsBool(WsDetail::WsISMDrop(GetEleOrder(Domain, 0)), Range);
	return true;
}

namespace Ws5Detail {

	// ===== W5 文件/元素小助手（与 WorkshopKRSData 匿名空间同构）=====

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
		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);
		std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
		FS.open(Path.c_str(), std::ios::in | std::ios::binary);
		if (!FS.is_open()) {
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return false;
		}
		bool Ok = true;
		try {
			FstreamReadIntentionalityObjectFunction(Fstream, Object);
		}
		catch (...) {
			Ok = false;
		}
		FS.close();
		ReleaseFstreamFunction(EmptyElement, Fstream);
		return Ok;
	}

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

	std::string StreamText(Element& S)
	{
		if (S.KeySpace == nullptr || S.Size == 0) return "";
		std::string T(S.KeySpace, S.Size);
		while (!T.empty() && T.back() == ''' + "'\\0'" + ''') T.pop_back();
		return T;
	}

	// 脚本名/op 名安全字符：仅 [A-Za-z0-9_.-]。
	bool SafeName(const std::string& N)
	{
		if (N.empty() || N.size() > 64) return false;
		for (char C : N) {
			if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') ||
				(C >= '0' && C <= '9') || C == '_' || C == '.' || C == '-')) {
				return false;
			}
		}
		return true;
	}
}

// ===== W5 脚本/建库原语 =====

// {lan流, pi流} → {ok Bool, fNodes, sNodes, err流, slm}：
// 内容写 %TEMP% 临时文件 → FstreamConstruct 双图编译 → 删临时文件。
// 后图节点数 0 视为编译失败；slm 仅 ok 时持有（调用方释放）。
bool WorkshopSolutionCompileFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace SolutionLanguageExplainManager_Struct;
	using namespace SolutionLanguageNodeOrder_Struct;

	Element U5;
	NewUIntElementFunction(EmptyElement, U5);
	GetUIntElement(U5) = 5;
	UIntNewElementOrderFunction(U5, Range);
	ReleaseElementFunction(EmptyElement, U5);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 2));
	Ws5Detail::MakeStream("", GetEleOrder(Range, 3));

	if (GetEleOrderSize(Domain) < 2) return true;
	Element& LanS = GetEleOrder(Domain, 0);
	Element& PiS = GetEleOrder(Domain, 1);
	if (LanS.KeySpace == nullptr || PiS.KeySpace == nullptr) {
		return true;
	}

	char TmpDir[MAX_PATH] = { 0 };
	GetTempPathA(MAX_PATH, TmpDir);
	std::string Base = std::string(TmpDir) + "qa_wsc_" +
		std::to_string(GetCurrentProcessId()) + "_" +
		std::to_string((unsigned long long)GetTickCount64());
	std::string LanPath = Base + ".lan";
	std::string PiPath = Base + ".pi";
	auto WriteTmp = [](const std::string& P, Element& S) -> bool {
		FILE* F = nullptr;
		if (fopen_s(&F, P.c_str(), "wb") != 0 || F == nullptr) return false;
		bool Ok = fwrite(S.KeySpace, 1, S.Size, F) == S.Size;
		fclose(F);
		return Ok;
	};
	if (!WriteTmp(LanPath, LanS) || !WriteTmp(PiPath, PiS)) {
		Ws5Detail::MakeStream("temp_write_failed", GetEleOrder(Range, 3));
		return true;
	}

	Element SLM;
	bool Ok = false;
	try {
		Element Address, FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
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

		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);
		SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(
			EmptyElement, SLM);
		Ok = true;
	}
	catch (...) {
		Ok = false;
	}
	DeleteFileA(LanPath.c_str());
	DeleteFileA(PiPath.c_str());

	auto Nodes = [](Element& SLM, unsigned int MapSlot) -> unsigned int {
		try {
			Element& FM = GetEleOrder(SLM, MapSlot);
			if (!ElementOrderSetTest(FM, ElementOrderSet) ||
				GetEleOrderSize(FM) <= SLNO_Parameter) return 0;
			Element& Prm = GetEleOrder(FM, SLNO_Parameter);
			if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
				GetEleOrderSize(Prm) <= SLNO_End) return 0;
			return GetUIntElement(GetEleOrder(Prm, SLNO_End));
		}
		catch (...) { return 0; }
	};

	if (!Ok) {
		Ws5Detail::MakeStream("compile_exception", GetEleOrder(Range, 3));
		ReleaseElementFunction(EmptyElement, SLM);
		return true;
	}
	unsigned int FN = Nodes(SLM, SL_FirstMap);
	unsigned int SN = Nodes(SLM, SL_SecoundMap);
	if (SN == 0) {
		Ws5Detail::MakeStream("empty_second_map", GetEleOrder(Range, 3));
		ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
		return true;
	}
	GetBoolElement(GetEleOrder(Range, 0)) = true;
	GetUIntElement(GetEleOrder(Range, 1)) = FN;
	GetUIntElement(GetEleOrder(Range, 2)) = SN;
	GetEleOrder(Range, 4) &= SLM;
	return true;
}

// {offset, archiveSI, cursorSI, slm, name流, folder流} → {ok Bool, endSI UInt}：
// 包装 SolutionArchiveWriteObjectsFunction；endSI = cursorSI+14。
bool WorkshopSolutionArchiveFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	Element U2;
	NewUIntElementFunction(EmptyElement, U2);
	GetUIntElement(U2) = 2;
	UIntNewElementOrderFunction(U2, Range);
	ReleaseElementFunction(EmptyElement, U2);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));

	if (GetEleOrderSize(Domain) < 6) return true;

	Element ADom, BOut, U6;
	NewUIntElementFunction(EmptyElement, U6);
	GetUIntElement(U6) = 6;
	UIntNewElementOrderFunction(U6, ADom);
	ReleaseElementFunction(EmptyElement, U6);
	GetEleOrder(ADom, 0) |= GetEleOrder(Domain, 0);
	GetEleOrder(ADom, 1) |= GetEleOrder(Domain, 1);
	GetEleOrder(ADom, 2) |= GetEleOrder(Domain, 2);
	GetEleOrder(ADom, 3) |= GetEleOrder(Domain, 3);
	GetEleOrder(ADom, 4) |= GetEleOrder(Domain, 4);
	GetEleOrder(ADom, 5) |= GetEleOrder(Domain, 5);
	NewBoolElementFunction(EmptyElement, BOut);
	bool Ok = false;
	try {
		SolutionArchiveWriteObjectsFunction(ADom, BOut);
		Ok = BOut.KeySpace != nullptr && BOut.Size == 1 && GetBoolElement(BOut);
	}
	catch (...) { Ok = false; }
	ReleaseElementFunction(EmptyElement, BOut);
	ReleaseElementFunction(EmptyElement, ADom);

	GetBoolElement(GetEleOrder(Range, 0)) = Ok;
	if (Ok) {
		GetUIntElement(GetEleOrder(Range, 1)) =
			GetUIntElement(GetEleOrder(Domain, 2)) + 14;
	}
	return true;
}

// {op流, archiveSI, flags} → Bool：向 Service 路由表对象追加/更新条目。
// 已注册同名 op 原地覆盖档案 SI/标志（幂等）；表对象不可读即失败。
bool WorkshopRouteRegisterFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace IntentionalitySuperIndex;
	WsDetail::WsBool(false, Range);
	if (GetEleOrderSize(Domain) < 3) return true;

	std::string Op = Ws5Detail::StreamText(GetEleOrder(Domain, 0));
	if (!Ws5Detail::SafeName(Op)) return true;
	unsigned int ArchiveSI = GetUIntElement(GetEleOrder(Domain, 1));
	unsigned int Flags = GetUIntElement(GetEleOrder(Domain, 2));

	const char* Path = "''' + P + '''";
	Element Obj;
	if (!Ws5Detail::ReadObjectFile(Path, Obj)) {
		ReleaseElementFunction(EmptyElement, Obj);
		return true;
	}
	Element Mat;
	ZeroElementFunction(EmptyElement, Mat);
	bool Found = Ws5Detail::ObjectReadSlot(Obj,
		ISIOffset + CannedData, Mat);
	if (!Found || Mat.KeySpace == nullptr ||
		Mat.Size < sizeof(unsigned int)) {
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return true;
	}

	struct E { std::string Op; unsigned int Archive; unsigned int Flags; };
	std::vector<E> Entries;
	char* Cur = Mat.KeySpace;
	char* End = Mat.KeySpace + Mat.Size;
	unsigned int N = *(unsigned int*)Cur; Cur += 4;
	bool Replaced = false;
	for (unsigned int I = 0; I < N && Cur + 4 <= End; I++) {
		unsigned int NL = *(unsigned int*)Cur; Cur += 4;
		if (Cur + NL + 8 > End) break;
		E Item;
		Item.Op.assign(Cur, NL);
		while (!Item.Op.empty() && Item.Op.back() == ''' + "'\\0'" + ''') Item.Op.pop_back();
		Cur += NL;
		Item.Archive = *(unsigned int*)Cur; Cur += 4;
		Item.Flags = *(unsigned int*)Cur; Cur += 4;
		if (Item.Op == Op) {
			Item.Archive = ArchiveSI;
			Item.Flags = Flags;
			Replaced = true;
		}
		Entries.push_back(Item);
	}
	if (!Replaced) Entries.push_back({ Op, ArchiveSI, Flags });
	ZeroElementFunction(EmptyElement, Mat);

	Element U;
	NewUIntElementFunction(EmptyElement, U);
	unsigned int NewLen = sizeof(unsigned int);
	for (auto& E : Entries) {
		NewLen += 12 + (unsigned int)E.Op.size() + 1;
	}
	GetUIntElement(U) = NewLen;
	Element NewMat;
	ResizeElementFunction(U, NewMat);
	ReleaseElementFunction(EmptyElement, U);
	char* WC = NewMat.KeySpace;
	*(unsigned int*)WC = (unsigned int)Entries.size(); WC += 4;
	for (auto& E : Entries) {
		unsigned int NL = (unsigned int)E.Op.size() + 1;
		*(unsigned int*)WC = NL; WC += 4;
		memcpy_s(WC, NL, E.Op.c_str(), NL); WC += NL;
		*(unsigned int*)WC = E.Archive; WC += 4;
		*(unsigned int*)WC = E.Flags; WC += 4;
	}

	{
		Element Quality, Pair, Idx;
		Ws5Detail::MakeSI(ISIOffset + CannedData, Quality);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, Idx);
		GetEleOrder(Pair, 0) |= Quality;
		GetEleOrder(Pair, 1) |= Obj;
		SelectIntentionalityObjectFunction(Pair, Idx);
		if (GetUIntElement(Idx) == UINT_MAX) {
			Ws5Detail::ObjectAddPair(Obj, Quality, NewMat);
		}
		else {
			GetEleOrder(Pair, 0) |= Idx;
			Element Old;
			GetEleOrder(Pair, 1) |= Obj;
			GetIntentionalityObjectFunction(Pair, Old);
			ReleaseElementFunction(EmptyElement, Old);
			GetEleOrder(Pair, 0) |= Idx;
			GetEleOrder(Pair, 1) &= NewMat;
			PutIntentionalityObjectFunction(Pair, Obj);
		}
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, Quality);
	}

	bool Ok = Ws5Detail::WriteObjectFile(Path, Obj);
	ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	GetBoolElement(Range) = Ok;
	return true;
}

// {folder流, offset, name流} → Bool：新建"数据型知识库"——
// 4 管理对象 + 基础信息(+4) + 空符号表(+5) + _version.txt=0。
// 区间 = [offset, offset+5]。folder 已存在即拒绝（不覆盖既有库）。
bool WorkshopKRSCreateFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace IntentionalitySuperIndex;
	WsDetail::WsBool(false, Range);
	if (GetEleOrderSize(Domain) < 3) return true;

	std::string Folder = Ws5Detail::StreamText(GetEleOrder(Domain, 0));
	unsigned int Off = GetUIntElement(GetEleOrder(Domain, 1));
	std::string Name = Ws5Detail::StreamText(GetEleOrder(Domain, 2));
	(void)Name;
	if (Folder.empty() || (Off & 0xFFFF) != 0) return true;
	if (Folder.back() != ''' + "'\\\\'" + ''' && Folder.back() != ''' + "'/'" + ''') Folder += ''' + "'\\\\'" + ''';
	if (GetFileAttributesA(Folder.c_str()) != INVALID_FILE_ATTRIBUTES) {
		return true;
	}
	if (!CreateDirectoryA(Folder.c_str(), nullptr)) return true;

	auto WriteObj = [&](unsigned int SI, Element& Obj) -> bool {
		return Ws5Detail::WriteObjectFile(
			Folder + std::to_string(SI) + ".txt", Obj);
	};
	const unsigned int LibEnd = Off + 5;
	Element UIntE;
	NewUIntElementFunction(EmptyElement, UIntE);

	// +0 ISIMI：[页数=1][{size, 首页SI}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element PageSI;
		Ws5Detail::MakeSI(Off + One_SuperIndex, PageSI);
		GetUIntElement(UIntE) = 8 + PageSI.Size;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
		*(unsigned int*)Mat.KeySpace = 1;
		*(unsigned int*)(Mat.KeySpace + 4) = PageSI.Size;
		memcpy_s(Mat.KeySpace + 8, PageSI.Size,
			PageSI.KeySpace, PageSI.Size);
		ReleaseElementFunction(EmptyElement, PageSI);
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +1 页对象：EmptyOrder [count=1][页SI][{Off+ISIMI, LibEnd}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element PageSI, BeginSI, EndSI;
		Ws5Detail::MakeSI(Off + One_SuperIndex, PageSI);
		Ws5Detail::MakeSI(Off + ISIMI, BeginSI);
		Ws5Detail::MakeSI(LibEnd, EndSI);
		GetUIntElement(UIntE) = 4 + (4 + PageSI.Size) + (4 + BeginSI.Size) * 2;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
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
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + One_SuperIndex, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +2 CannedData：空对象
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		if (!WriteObj(Off + CannedData, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +3 SIID：[区间数=1][{Off+ISIMI, LibEnd}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element BeginSI, EndSI;
		Ws5Detail::MakeSI(Off + ISIMI, BeginSI);
		Ws5Detail::MakeSI(LibEnd, EndSI);
		GetUIntElement(UIntE) = 4 + (4 + BeginSI.Size) * 2;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
		char* Cur = Mat.KeySpace;
		*(unsigned int*)Cur = 1; Cur += 4;
		*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
		memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
		*(unsigned int*)Cur = EndSI.Size; Cur += 4;
		memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
		ReleaseElementFunction(EmptyElement, BeginSI);
		ReleaseElementFunction(EmptyElement, EndSI);
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + SIIDI, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +4 基础信息：{E_Belong_S→Off+ISIMI, CoreKRSMapTable→Off+5}
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Q, V;
		Ws5Detail::MakeSI(Off + E_Belong_S, Q);
		Ws5Detail::MakeSI(Off + ISIMI, V);
		Ws5Detail::ObjectAddPair(Obj, Q, V);
		ReleaseElementFunction(EmptyElement, Q);
		ReleaseElementFunction(EmptyElement, V);
		Ws5Detail::MakeSI(Off + CoreKRSMapTable, Q);
		Ws5Detail::MakeSI(Off + 5, V);
		Ws5Detail::ObjectAddPair(Obj, Q, V);
		ReleaseElementFunction(EmptyElement, Q);
		ReleaseElementFunction(EmptyElement, V);
		if (!WriteObj(Off + 4, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +5 符号表实例：CannedData = [u32 0] 空清单（数据型库无导出符号）
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element Mat;
		GetUIntElement(UIntE) = sizeof(unsigned int);
		ResizeElementFunction(UIntE, Mat);
		*(unsigned int*)Mat.KeySpace = 0;
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + 5, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	{
		FILE* F = nullptr;
		if (fopen_s(&F, (Folder + "_version.txt").c_str(), "wb") == 0 && F) {
			fwrite("0", 1, 1, F);
			fclose(F);
		}
	}
	ReleaseElementFunction(EmptyElement, UIntE);
	GetBoolElement(Range) = true;
	return true;
}
}
extern "C" {'''

# w5 内嵌的命名空间尾是 Q_A 收尾——只取 "namespace Ws5Detail" 到文件
# 尾的 Q_A 闭合大括号前的一段，插到源文件同名闭合大括号之前。
w5body = w5[w5.index('namespace Ws5Detail'):w5.rindex(chr(10) + '}' + chr(10) + 'extern "C" {')]
iQ = s.rindex(chr(10) + '}' + chr(10) + 'extern "C" {')
s = s[:iQ+1] + w5body + s[iQ+1:]

old_exp = '''	__declspec(dllexport) Q_A::Map WorkshopISMDrop(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopISMDropFunction);
}'''
new_exp = '''	__declspec(dllexport) Q_A::Map WorkshopISMDrop(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopISMDropFunction);
	__declspec(dllexport) Q_A::Map WorkshopSolutionCompile(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopSolutionCompileFunction);
	__declspec(dllexport) Q_A::Map WorkshopSolutionArchive(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopSolutionArchiveFunction);
	__declspec(dllexport) Q_A::Map WorkshopRouteRegister(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopRouteRegisterFunction);
	__declspec(dllexport) Q_A::Map WorkshopKRSCreate(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopKRSCreateFunction);
}'''
assert old_exp in s
s = s.replace(old_exp, new_exp)

io.open(p, 'w', encoding='utf-8-sig', newline='').write(s)
print('Workshop.cpp patched OK')
