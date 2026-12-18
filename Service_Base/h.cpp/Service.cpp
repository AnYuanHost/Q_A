#include"Service.h"
#include <set>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
#include"ServiceObjectIO.h"
#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<fstream>
#include<string>
#include<vector>
#include<algorithm>
#include<atomic>
#include<map>
#include<unordered_set>

extern "C" int MemProbeLiveQuery(void* P);
namespace Q_A {
	static bool SvcRouteDiagOn()
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr && E[0] != '0') ? 1 : 0;
			if (E) free(E);
		}
		return Dbg != 0;
	}

	namespace {
	constexpr unsigned int SvcRouteFlagWrite = 1;
	constexpr unsigned int SvcRouteFlagInfra = 2;
	// ===== 在途请求门闩（前置声明，见路由表段注释）=====
	// 在途截止时间戳（GetTickCount64 ms）：0=空闲；异常未释放的占用
	// 最多挂起 30s 后自动失效，防单个坏请求锁死全部服务 op。
	static std::atomic<unsigned long long> SvcRequestBusyUntil{ 0 };
	constexpr unsigned long long SvcRequestBusyMs = 30000;
		// ===== TLV 标签（与类型包类型码一致，见 kernel-service-protocol skill）=====
		constexpr unsigned char TagEmpty = 0x00;
		constexpr unsigned char TagBool = 0x01;
		constexpr unsigned char TagUInt = 0x02;
		constexpr unsigned char TagStream = 0x03;
		constexpr unsigned char TagOrder = 0x04;

		constexpr unsigned int FileMagicRequest = 0x51535251;	// "QSRQ"
		constexpr unsigned int FileMagicResponse = 0x51535250;	// "QSRP"
		constexpr unsigned int FileVersion = 1;

		// ===== 元素小助手 =====
		void MakeUInt(unsigned int Value, Element& Out)
		{
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = Value;
		}

		void MakeBool(bool Value, Element& Out)
		{
			NewBoolElementFunction(EmptyElement, Out);
			GetBoolElement(Out) = Value;
		}

		void MakeBytes(const void* Data, unsigned int Size, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Size;
			ResizeElementFunction(U, Out);
			if (Size > 0) {
				memcpy_s(Out.KeySpace, Out.Size, Data, Size);
			}
			ReleaseElementFunction(EmptyElement, U);
		}

		// 元素流 → 标准字符串（不依赖 NUL 结尾，强制补零便于 Win32 API）。
		std::string StreamToString(Element& Stream)
		{
			if (Stream.KeySpace == nullptr || Stream.Size == 0) {
				return std::string();
			}
			return std::string(Stream.KeySpace,
				Stream.KeySpace + Stream.Size - (Stream.KeySpace[Stream.Size - 1] == 0 ? 1 : 0));
		}

		// ===== 类型包结构读写 =====
		// 类型包 = Order[2] {类型码 UInt, 内容元素}。
		unsigned int PackageType(Element& Package)
		{
			if (Package.KeySpace == nullptr ||
				Package.Size != 2 * sizeof(Element)) {
				return UINT_MAX;
			}
			Element& TypeEle = GetEleOrder(Package, 0);
			if (TypeEle.Size != sizeof(unsigned int)) {
				return UINT_MAX;
			}
			return GetUIntElement(TypeEle);
		}

		Element& PackageContent(Element& Package)
		{
			return GetEleOrder(Package, 1);
		}

		unsigned int PackageOrderSize(Element& Package)
		{
			Element& Content = PackageContent(Package);
			if (Content.KeySpace == nullptr) {
				return 0;
			}
			return GetEleOrderSize(Content);
		}

// Deep release: ReleaseElementFunction only frees the outer KeySpace and does
// NOT recurse into slots. A typed package holds one independent new[] buffer
// per slot, so a shallow release leaks all inner buffers (that is exactly the
// per-response leak: root {tag, Order[4]} plus one pair per Order item).
// Recursion rule: only treat it as an order when Size is a multiple of
// sizeof(Element); otherwise release it as a plain byte stream.
void ReleaseOrderDeep(Element& E)
{
	if (E.KeySpace == nullptr || E.Size == 0) {
		E.Size = 0;
		E.KeySpace = nullptr;
		return;
	}
	if (E.Size % sizeof(Element) == 0) {
		const unsigned int N = E.Size / sizeof(Element);
		for (unsigned int I = 0; I < N; I++) {
			Element& C = GetEleOrder(E, I);
			// Guard: recurse only into pointers this allocator really handed out.
			// A byte stream can also be a multiple of sizeof(Element); reading it
			// as an Element array would take garbage as a pointer and crash.
			if (C.KeySpace != nullptr && MemProbeLiveQuery(C.KeySpace)) {
				ReleaseOrderDeep(C);
			}
			else {
				C.Size = 0;
				C.KeySpace = nullptr;
			}
		}
	}
	ReleaseElementFunction(EmptyElement, E);
}

		// 类型包深拷贝（内容按类型递归——Order 子项视为类型包）。
		void CopyTypedPackage(Element& Src, Element& Dst)
		{
			NewOrderedPairFunction(EmptyElement, Dst);
			// 空源元素（&&= 移空或零初始化槽）=> 产出 TagEmpty 空包，禁止裸 GetEleOrder 越界
			if (Src.KeySpace == nullptr || Src.Size < 1 ||
				!ElementOrderSetTest(Src, ElementOrderSet) || GetEleOrderSize(Src) < 2) {
				MakeUInt(TagEmpty, GetEleOrder(Dst, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Dst, 1));
				return;
			}
			CopyElementFunction(GetEleOrder(Src, 0), GetEleOrder(Dst, 0));

			Element& SrcContent = GetEleOrder(Src, 1);
			if (PackageType(Src) == TagOrder && SrcContent.KeySpace != nullptr) {
				Element U;
				MakeUInt(GetEleOrderSize(SrcContent), U);
				UIntNewElementOrderFunction(U, GetEleOrder(Dst, 1));
				ReleaseElementFunction(EmptyElement, U);
				for (unsigned int midI = 0; midI < GetEleOrderSize(SrcContent); midI++) {
					CopyTypedPackage(GetEleOrder(SrcContent, midI),
						GetEleOrder(GetEleOrder(Dst, 1), midI));
				}
			}
			else {
				CopyElementFunction(SrcContent, GetEleOrder(Dst, 1));
			}
		}

		// ===== TLV 编码（递归进 std::string）=====
		void EncodeInto(Element& Package, std::string& Out)
		{
			unsigned int Type = PackageType(Package);
			unsigned char Tag = (Type <= TagOrder) ? (unsigned char)Type : TagEmpty;
			Out.push_back((char)Tag);

			Element& Content = PackageContent(Package);
			auto PutU32 = [&](unsigned int V) {
				Out.append((char*)&V, (char*)&V + sizeof(unsigned int));
			};

			switch (Tag) {
			case TagBool: {
				unsigned char V = (Content.Size != 0 && Content.KeySpace != nullptr &&
					Content.KeySpace[0] != 0) ? 1 : 0;
				Out.push_back((char)V);
				break;
			}
			case TagUInt: {
				unsigned int V = 0;
				if (Content.Size == sizeof(unsigned int) && Content.KeySpace != nullptr) {
					V = *(unsigned int*)Content.KeySpace;
				}
				PutU32(V);
				break;
			}
			case TagStream: {
				PutU32(Content.KeySpace != nullptr ? Content.Size : 0);
				if (Content.KeySpace != nullptr && Content.Size > 0) {
					Out.append(Content.KeySpace, Content.KeySpace + Content.Size);
				}
				break;
			}
			case TagOrder: {
				unsigned int Count = Content.KeySpace != nullptr ? GetEleOrderSize(Content) : 0;
				PutU32(Count);
				for (unsigned int midI = 0; midI < Count; midI++) {
					EncodeInto(GetEleOrder(Content, midI), Out);
				}
				break;
			}
			default:
				break;	// Empty：无负载
			}
		}

		// ===== TLV 解码 =====
		struct DecodeCursor {
			const char* Cur;
			const char* End;
		};

		bool ReadU32(DecodeCursor& C, unsigned int& V)
		{
			if (C.Cur + sizeof(unsigned int) > C.End) {
				return false;
			}
			V = *(const unsigned int*)C.Cur;
			C.Cur += sizeof(unsigned int);
			return true;
		}

		// 解码一个元素 → 类型包（内容所有权移交 Dst[1]）。
		bool DecodeInto(DecodeCursor& C, Element& Dst)
		{
			if (C.Cur >= C.End) {
				return false;
			}
			unsigned char Tag = (unsigned char)*C.Cur++;

			NewOrderedPairFunction(EmptyElement, Dst);
			MakeUInt((unsigned int)Tag, GetEleOrder(Dst, 0));

			unsigned int Value = 0;
			switch (Tag) {
			case TagEmpty:
				ZeroElementFunction(EmptyElement, GetEleOrder(Dst, 1));
				break;
			case TagBool: {
				if (C.Cur >= C.End) {
					return false;
				}
				MakeBool(*C.Cur++ != 0, GetEleOrder(Dst, 1));
				break;
			}
			case TagUInt: {
				if (!ReadU32(C, Value)) {
					return false;
				}
				MakeUInt(Value, GetEleOrder(Dst, 1));
				break;
			}
			case TagStream: {
				if (!ReadU32(C, Value) || C.Cur + Value > C.End) {
					return false;
				}
				MakeBytes(C.Cur, Value, GetEleOrder(Dst, 1));
				C.Cur += Value;
				break;
			}
			case TagOrder: {
				if (!ReadU32(C, Value)) {
					return false;
				}
				Element U;
				MakeUInt(Value, U);
				UIntNewElementOrderFunction(U, GetEleOrder(Dst, 1));
				ReleaseElementFunction(EmptyElement, U);
				for (unsigned int midI = 0; midI < Value; midI++) {
					if (!DecodeInto(C, GetEleOrder(GetEleOrder(Dst, 1), midI))) {
						return false;
					}
				}
				break;
			}
			default:
				return false;
			}
			return true;
		}

		// ===== 文件小助手 =====
		bool ReadWholeFile(const std::string& Path, std::string& Out)
		{
			HANDLE H = CreateFileA(Path.c_str(), GENERIC_READ, FILE_SHARE_READ,
				nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (H == INVALID_HANDLE_VALUE) {
				return false;
			}
			LARGE_INTEGER Sz;
			if (!GetFileSizeEx(H, &Sz)) {
				CloseHandle(H);
				return false;
			}
			Out.resize((size_t)Sz.QuadPart);
			DWORD Read = 0;
			bool Ok = Sz.QuadPart == 0 ||
				(ReadFile(H, Out.data(), (DWORD)Out.size(), &Read, nullptr) &&
					Read == (DWORD)Out.size());
			CloseHandle(H);
			return Ok;
		}

		bool WriteWholeFile(const std::string& Path, const std::string& Data)
		{
			HANDLE H = CreateFileA(Path.c_str(), GENERIC_WRITE, 0,
				nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (H == INVALID_HANDLE_VALUE) {
				return false;
			}
			DWORD Written = 0;
			bool Ok = Data.empty() ||
				(WriteFile(H, Data.data(), (DWORD)Data.size(), &Written, nullptr) &&
					Written == (DWORD)Data.size());
			CloseHandle(H);
			return Ok;
		}

		// 扫描 requests 目录取序号最小的 .req（文件名 <十进制序号>.req，
		// 兼容 <seq>-<op>.req 形态）；返回完整路径，无则空串。
		std::string PickOldestRequest(const std::string& ReqDir, unsigned int& SeqOut)
		{
			std::string Pattern = ReqDir + "\\*.req";
			WIN32_FIND_DATAA FD;
			HANDLE H = FindFirstFileA(Pattern.c_str(), &FD);
			if (H == INVALID_HANDLE_VALUE) {
				return std::string();
			}
			std::string Best;
			unsigned int BestSeq = UINT_MAX;
			do {
				if (FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
					continue;
				}
				unsigned int Seq = 0;
				const char* P = FD.cFileName;
				if (*P < '0' || *P > '9') {
					continue;
				}
				while (*P >= '0' && *P <= '9') {
					Seq = Seq * 10 + (unsigned int)(*P - '0');
					P++;
				}
				if (Seq < BestSeq) {
					BestSeq = Seq;
					Best = FD.cFileName;
				}
			} while (FindNextFileA(H, &FD));
			FindClose(H);
			SeqOut = BestSeq;
			return Best.empty() ? std::string() : ReqDir + "\\" + Best;
		}

		// 尝试读取并解码一个请求文件；成功返回 true 并删除源文件（认领），
		// 解析失败把文件改名为 .bad 隔离并返回 false 让调用方扫下一个。
		bool ClaimRequestFile(const std::string& Path, Element& Package)
		{
			std::string Data;
			if (!ReadWholeFile(Path, Data)) {
				return false;
			}
			unsigned int Value = 0;
			DecodeCursor C{ Data.data(), Data.data() + Data.size() };
			bool Ok = ReadU32(C, Value) && Value == FileMagicRequest &&
				ReadU32(C, Value) && Value == FileVersion &&
				DecodeInto(C, Package);
			if (Ok) {
				DeleteFileA(Path.c_str());
				return true;
			}
			MoveFileExA(Path.c_str(), (Path + ".bad").c_str(),
				MOVEFILE_REPLACE_EXISTING);
			return false;
		}
	}

	// 请求 op 名（{4, Order[3]{seq, op, params}} 的 op 段），失败返回空串。
	std::string RequestOpName(Element& Package)
	{
		if (PackageType(Package) != TagOrder || PackageOrderSize(Package) < 2) {
			return std::string();
		}
		Element& OpPkg = GetEleOrder(PackageContent(Package), 1);
		if (PackageType(OpPkg) != TagStream ||
			PackageContent(OpPkg).KeySpace == nullptr || PackageContent(OpPkg).Size < 1) {
			return std::string();
		}
		return std::string(PackageContent(OpPkg).KeySpace, PackageContent(OpPkg).Size - 1);
	}

	// op 过滤认领：仅当请求 op 属于 Allowed（逗号分隔）时认领（删源文件）。
	// Allowed 为空 = 不过滤（认领任意 op）。不匹配时保留文件给其他消费者。
	bool ClaimRequestFileFiltered(const std::string& Path, Element& Package,
		const std::string& Allowed)
{
		std::string Data;
		if (!ReadWholeFile(Path, Data)) {
			return false;
		}
		unsigned int Value = 0;
		DecodeCursor C{ Data.data(), Data.data() + Data.size() };
		bool Ok = ReadU32(C, Value) && Value == FileMagicRequest &&
			ReadU32(C, Value) && Value == FileVersion &&
			DecodeInto(C, Package);
		if (!Ok) {
			MoveFileExA(Path.c_str(), (Path + ".bad").c_str(),
				MOVEFILE_REPLACE_EXISTING);
			return false;
		}
		if (!Allowed.empty()) {
			std::string List = Allowed;
			bool Deny = false;
			if (!List.empty() && List.front() == '!') {
				Deny = true;
				List.erase(List.begin());
			}
			std::string Op = RequestOpName(Package);
			bool Match = false;
			size_t Start = 0;
			while (Start <= List.size() && !Match) {
				size_t End = List.find(',', Start);
				if (End == std::string::npos) End = List.size();
				if (Op == List.substr(Start, End - Start)) Match = true;
				Start = End + 1;
			}
			if (SvcRouteDiagOn()) {
				fprintf(stderr, "[CLM] op=%s match=%d deny=%d file=%s\n",
					Op.c_str(), (int)Match, (int)Deny, Path.c_str());
				fflush(stderr);
			}
			if (Match == Deny) {
				ZeroElementFunction(EmptyElement, Package);	// 解码结果丢弃，文件保留
				return false;
			}
		}
		DeleteFileA(Path.c_str());
		if (SvcRouteDiagOn()) {
			fprintf(stderr, "[RL] s%d\n", 5); fflush(stderr);
		}
		return true;
	}

	// 按 seq 升序枚举候选请求路径（跳过 Skip 中的文件），供过滤认领逐个尝试。
	std::vector<std::string> ListRequestPaths(const std::string& ReqDir)
	{
		std::vector<std::pair<unsigned int, std::string>> Found;
		std::string Pattern = ReqDir + "\\*.req";
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA(Pattern.c_str(), &FD);
		if (H == INVALID_HANDLE_VALUE) {
			return {};
		}
		do {
			if (FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			unsigned int Seq = 0;
			const char* P = FD.cFileName;
			if (*P < '0' || *P > '9') continue;
			while (*P >= '0' && *P <= '9') { Seq = Seq * 10 + (unsigned int)(*P - '0'); P++; }
			Found.push_back({ Seq, FD.cFileName });
		} while (FindNextFileA(H, &FD));
		FindClose(H);
		std::sort(Found.begin(), Found.end(),
			[](const std::pair<unsigned int, std::string>& A,
				const std::pair<unsigned int, std::string>& B) { return A.first < B.first; });
		std::vector<std::string> Out;
		for (auto& F : Found) Out.push_back(ReqDir + "\\" + F.second);
		return Out;
	}

	bool ServicePackFunction(Element& Domain, Element& Range)
	{
		// Domain = {类型码 UInt, 内容元素}——内容深拷贝移交（类型包自持）。
		// Always-on: the type code is the single thing the whole form chain
		// hangs on. When a .pi SuperIndex leaf fails to resolve, Domain[0]
		// arrives as UINT_MAX and every produced package silently degrades
		// (the form still writes, but with an empty title/field list).
		{
			// Print only the anomalous calls: a healthy type code is 0..4, so
			// anything else means the SuperIndex leaf behind Domain[0] did not
			// resolve. Printing every call buries the one that matters.
			Element& T0 = GetEleOrder(Domain, 0);
			Element& C0 = GetEleOrder(Domain, 1);
			long TV = (T0.KeySpace != nullptr && T0.Size == sizeof(unsigned int)) ?
				(long)GetUIntElement(T0) : -1;
			if (TV < 0 || TV > 4) {
				static unsigned int s_Bad = 0;
				if (s_Bad < 16) {
					s_Bad++;
					fprintf(stderr, "[PACKBAD] dn=%u d0sz=%u d0ks=%d t=%ld csz=%u cks=%d%c",
						GetEleOrderSize(Domain), (unsigned int)T0.Size,
						(int)(T0.KeySpace != nullptr), TV,
						(unsigned int)C0.Size, (int)(C0.KeySpace != nullptr), 10);
					fflush(stderr);
				}
			}
		}
		NewOrderedPairFunction(EmptyElement, Range);
		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, 0));
		CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(Range, 1));
		return true;
	}

	bool ServiceEncodeFunction(Element& Domain, Element& Range)
	{
		std::string Bytes;
		EncodeInto(GetEleOrder(Domain, 0), Bytes);
		MakeBytes(Bytes.data(), (unsigned int)Bytes.size(), Range);
		return true;
	}

	bool ServiceDecodeFunction(Element& Domain, Element& Range)
	{
		Element& Stream = GetEleOrder(Domain, 0);
		DecodeCursor C{ Stream.KeySpace, Stream.KeySpace + Stream.Size };
		if (!DecodeInto(C, Range)) {
			Element ExcElement;
			throw ExcElement;
		}
		return true;
	}

	bool ServiceRequestNextFunction(Element& Domain, Element& Range)
	{
		std::string Dir = StreamToString(GetEleOrder(Domain, 0));
		if (Dir.empty()) {
			Dir = "..\\..\\KRS\\Service_Exchange";
		}
		unsigned int TimeoutMs = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		// Domain[2]（可选）：允许认领的 op 名单（逗号分隔流）。空 = 不过滤。
		// 引擎脚本用它在与宿主 dispatch 共存时只认领自己覆盖的 op。
		std::string AllowedOps;
		if (GetEleOrderSize(Domain) > 2) {
			Element& Filter = GetEleOrder(Domain, 2);
			if (Filter.KeySpace != nullptr && Filter.Size > 0) {
				AllowedOps.assign(Filter.KeySpace, Filter.Size);
				if (!AllowedOps.empty() && AllowedOps.back() == '\0') AllowedOps.pop_back();
			}
		}

		CreateDirectoryA(Dir.c_str(), nullptr);
		std::string ReqDir = Dir + "\\requests";
		CreateDirectoryA(ReqDir.c_str(), nullptr);
		CreateDirectoryA((Dir + "\\responses").c_str(), nullptr);

		// Range = Order[3] {命中 Bool, 请求类型包, 路径流}——先填未命中。
		Element U;
		MakeUInt(3, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MakeBool(false, GetEleOrder(Range, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 2));

		unsigned long long Deadline = GetTickCount64() + TimeoutMs;
		for (;;) {
			for (const std::string& Path : ListRequestPaths(ReqDir)) {
				Element Package;
				ZeroElementFunction(EmptyElement, Package);
				if (ClaimRequestFileFiltered(Path, Package, AllowedOps)) {
					GetBoolElement(GetEleOrder(Range, 0)) = true;
					GetEleOrder(Range, 1) &= Package;
					// Package was moved into Range by &= (ownership transferred),
					// so it must NOT be released here; the other branch does it.
					std::string PathCopy = Path;
					MakeBytes(PathCopy.c_str(), (unsigned int)PathCopy.size() + 1,
						GetEleOrder(Range, 2));
					return true;
				}
				ReleaseElementFunction(EmptyElement, Package);
			}
			if (TimeoutMs == 0 || GetTickCount64() >= Deadline) {
				return true;
			}
			// 2ms 粒度轮询（配合 daemon 侧 timeBeginPeriod(1)）：把请求认领尾延迟压至 ~1ms，
			// 单目录 FindFirstFileA 在页缓存命中下仅十余微秒，稳态 CPU 占比 <0.3%。
			Sleep(2);
		}
	}

	bool ServiceRespondFunction(Element& Domain, Element& Range)
	{
		std::string Dir = StreamToString(GetEleOrder(Domain, 0));
		if (Dir.empty()) {
			Dir = "..\\..\\KRS\\Service_Exchange";
		}
		Element& ReqPackage = GetEleOrder(Domain, 1);
		Element& RespOrder = GetEleOrder(Domain, 2);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) = false;

		// 请求根 = 类型包 {4, Order[3]{seqPkg, opPkg, paramsPkg}}。
		unsigned int Seq = 0;
		if (PackageType(ReqPackage) == TagOrder && PackageOrderSize(ReqPackage) >= 1) {
			Element& SeqPkg = GetEleOrder(PackageContent(ReqPackage), 0);
			if (PackageType(SeqPkg) == TagUInt &&
				PackageContent(SeqPkg).Size == sizeof(unsigned int)) {
				Seq = GetUIntElement(PackageContent(SeqPkg));
			}
		}

		// 响应根 = 类型包 {4, Order[4]{seqPkg, okPkg, payloadPkg, errPkg}}。
		Element Root;
		NewOrderedPairFunction(EmptyElement, Root);
		MakeUInt(TagOrder, GetEleOrder(Root, 0));
		Element U;
		MakeUInt(4, U);
		UIntNewElementOrderFunction(U, GetEleOrder(Root, 1));
		ReleaseElementFunction(EmptyElement, U);

		Element SeqPkg;
		NewOrderedPairFunction(EmptyElement, SeqPkg);
		MakeUInt(TagUInt, GetEleOrder(SeqPkg, 0));
		MakeUInt(Seq, GetEleOrder(SeqPkg, 1));
		GetEleOrder(GetEleOrder(Root, 1), 0) &= SeqPkg;

		unsigned int RespSize = GetEleOrderSize(RespOrder) >= 3 ? 3 : GetEleOrderSize(RespOrder);
		for (unsigned int midI = 0; midI < RespSize; midI++) {
			CopyTypedPackage(GetEleOrder(RespOrder, midI),
				GetEleOrder(GetEleOrder(Root, 1), midI + 1));
		}
		for (unsigned int midI = RespSize; midI < 3; midI++) {
			Element EmptyPkg;
			NewOrderedPairFunction(EmptyElement, EmptyPkg);
			MakeUInt(TagEmpty, GetEleOrder(EmptyPkg, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(EmptyPkg, 1));
			GetEleOrder(GetEleOrder(Root, 1), midI + 1) &= EmptyPkg;
		}

		std::string Bytes;
		unsigned int V = FileMagicResponse;
		Bytes.append((char*)&V, (char*)&V + 4);
		V = FileVersion;
		Bytes.append((char*)&V, (char*)&V + 4);
		EncodeInto(Root, Bytes);
		ReleaseOrderDeep(Root);

		std::string RspDir = Dir + "\\responses";
		CreateDirectoryA(Dir.c_str(), nullptr);
		CreateDirectoryA(RspDir.c_str(), nullptr);
		std::string Target = RspDir + "\\" + std::to_string(Seq) + ".rsp";
		std::string Tmp = Target + ".tmp";
		if (!WriteWholeFile(Tmp, Bytes)) {
			SvcRequestBusyUntil.store(0);
			return true;
		}
		GetBoolElement(Range) =
			MoveFileExA(Tmp.c_str(), Target.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
		SvcRequestBusyUntil.store(0);
		return true;
	}

	void ExtractField(Element& ReqPackage, std::string& Name, Element& Range)
	{
		
		

		ZeroElementFunction(EmptyElement, Range);
		if (PackageType(ReqPackage) != TagOrder || PackageOrderSize(ReqPackage) < 3) {
			return;
		}
		Element& Root = PackageContent(ReqPackage);

		unsigned int Slot = UINT_MAX;
		if (Name == "seq") Slot = 0;
		else if (Name == "op") Slot = 1;
		else if (Name == "params") Slot = 2;
		if (Slot != UINT_MAX) {
			Element& Pkg = GetEleOrder(Root, Slot);
			CopyElementFunction(PackageContent(Pkg), Range);
			return;
		}

		// params 序偶表：每项 = Order[2]{名类型包, 值类型包}。
		Element& Params = PackageContent(GetEleOrder(Root, 2));
		if (Params.KeySpace == nullptr) {
			return;
		}
		for (unsigned int midI = 0; midI < GetEleOrderSize(Params); midI++) {
			Element& PairPkg = GetEleOrder(Params, midI);
			// 序偶本身也是类型包：TagOrder{内容=Order[2]{名包,值包}}。
			if (PackageType(PairPkg) != TagOrder) {
				continue;
			}
			Element& Pair = PackageContent(PairPkg);
			if (Pair.KeySpace == nullptr || GetEleOrderSize(Pair) < 2) {
				continue;
			}
			Element& NamePkg = GetEleOrder(Pair, 0);
			if (PackageType(NamePkg) != TagStream) {
				continue;
			}
			if (StreamToString(PackageContent(NamePkg)) == Name) {
				Element& ValuePkg = GetEleOrder(Pair, 1);
				if (PackageType(ValuePkg) == TagOrder) {
					// Order 值：内容为子类型包序——拷贝整个内容序。
					Element& ValueContent = PackageContent(ValuePkg);
					Element U;
					MakeUInt(GetEleOrderSize(ValueContent), U);
					UIntNewElementOrderFunction(U, Range);
					ReleaseElementFunction(EmptyElement, U);
					for (unsigned int midJ = 0; midJ < GetEleOrderSize(ValueContent); midJ++) {
						CopyTypedPackage(GetEleOrder(ValueContent, midJ),
							GetEleOrder(Range, midJ));
					}
				}
				else {
					CopyElementFunction(PackageContent(ValuePkg), Range);
				}
				return;
			}
		}
		return;
	}


	// ===== 追加基础指令 =====
	// OrderItem {序元素, UInt 下标} → 序中元素的深拷贝（防视图悬空）。
	bool ServiceOrderItemFunction(Element& Domain, Element& Range)
	{
		Element& Order = GetEleOrder(Domain, 0);
		unsigned int Idx = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : UINT_MAX;
		ZeroElementFunction(EmptyElement, Range);
		if (Order.KeySpace != nullptr && Idx < GetEleOrderSize(Order)) {
			CopyElementFunction(GetEleOrder(Order, Idx), Range);
		}
		return true;
	}

	// OrderItemKeep {序, 索引} → 元素：输入为空序/越界时**不动 Range**
	// ——Range 槽保留绑定值，写回后语境项还原原样。专供 Loop 的
	// SvcPackage 槽：无请求轮不清空，在途解法跨轮仍读到在途请求包。
	bool ServiceOrderItemKeepFunction(Element& Domain, Element& Range)
	{
		Element& Order = GetEleOrder(Domain, 0);
		unsigned int Idx = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : UINT_MAX;
		if (Order.KeySpace == nullptr || Idx >= GetEleOrderSize(Order) ||
			NullElementSetTest(GetEleOrder(Order, Idx), NullElementSet)) {
			return true;
		}
		ZeroElementFunction(EmptyElement, Range);
		CopyElementFunction(GetEleOrder(Order, Idx), Range);
		return true;
	}

	// FieldEq {请求包, 名, 期望流} → Bool（字段流值字节相等）。
	bool ServiceFieldEqFunction(Element& Domain, Element& Range)
	{
		std::string Name = StreamToString(GetEleOrder(Domain, 1));
		Element Value;
		ZeroElementFunction(EmptyElement, Value);
		ExtractField(GetEleOrder(Domain, 0), Name, Value);

		Element& Expected = GetEleOrder(Domain, 2);
		bool Eq = Value.KeySpace != nullptr && Expected.KeySpace != nullptr &&
			Value.Size == Expected.Size &&
			memcmp(Value.KeySpace, Expected.KeySpace, Value.Size) == 0;
		ReleaseElementFunction(EmptyElement, Value);
		MakeBool(Eq, Range);
		return true;
	}

	// ResponseMake {ok Bool, payload 类型包, err 流} → 响应 Order[3]。
	bool ServiceResponseMakeFunction(Element& Domain, Element& Range)
	{
		Element U;
		MakeUInt(3, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		// slot0 = Bool 类型包 {1, ok}
		Element& OkPkg = GetEleOrder(Range, 0);
		NewOrderedPairFunction(EmptyElement, OkPkg);
		MakeUInt(TagBool, GetEleOrder(OkPkg, 0));
		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(OkPkg, 1));

		// slot1 = payload 类型包（按类型递归深拷贝）
		CopyTypedPackage(GetEleOrder(Domain, 1), GetEleOrder(Range, 1));

		// slot2 = Stream 类型包 {3, err}
		Element& ErrPkg = GetEleOrder(Range, 2);
		NewOrderedPairFunction(EmptyElement, ErrPkg);
		MakeUInt(TagStream, GetEleOrder(ErrPkg, 0));
		CopyElementFunction(GetEleOrder(Domain, 2), GetEleOrder(ErrPkg, 1));
		return true;
	}

	bool ServiceOrFunction(Element& Domain, Element& Range)
	{
		bool A = GetEleOrder(Domain, 0).KeySpace != nullptr &&
			GetEleOrder(Domain, 0).Size != 0 && GetEleOrder(Domain, 0).KeySpace[0] != 0;
		bool B = GetEleOrder(Domain, 1).KeySpace != nullptr &&
			GetEleOrder(Domain, 1).Size != 0 && GetEleOrder(Domain, 1).KeySpace[0] != 0;
		MakeBool(A || B, Range);
		return true;
	}

	bool ServiceNotFunction(Element& Domain, Element& Range)

	{

		bool A = GetEleOrder(Domain, 0).KeySpace != nullptr &&

			GetEleOrder(Domain, 0).Size != 0 && GetEleOrder(Domain, 0).KeySpace[0] != 0;

		MakeBool(!A, Range);

		return true;

	}

	bool ServiceAndFunction(Element& Domain, Element& Range)
	{
		bool A = GetEleOrder(Domain, 0).KeySpace != nullptr &&
			GetEleOrder(Domain, 0).Size != 0 && GetEleOrder(Domain, 0).KeySpace[0] != 0;
		bool B = GetEleOrder(Domain, 1).KeySpace != nullptr &&
			GetEleOrder(Domain, 1).Size != 0 && GetEleOrder(Domain, 1).KeySpace[0] != 0;
		MakeBool(A && B, Range);
		return true;
	}

	bool ServiceFieldFunction(Element& Domain, Element& Range)
	{
		std::string Name = StreamToString(GetEleOrder(Domain, 1));
		ExtractField(GetEleOrder(Domain, 0), Name, Range);
		return true;
	}
	namespace {
		// ===== 载荷构造助手（与服务守护同构）=====
		// 序子项一律 &= 移交所有权：序释放只 delete[] 子项槽数组、不递归子项
		// KeySpace——移交后子项缓冲按约定驻留，打包产物中的浅拷贝引用恒有效。
		void SvcPack(unsigned int Tag, Element& Content, Element& Pkg)
		{
			Element Domain, U;
			MakeUInt(2, U);
			UIntNewElementOrderFunction(U, Domain);
			ReleaseElementFunction(EmptyElement, U);
			MakeUInt(Tag, GetEleOrder(Domain, 0));
			GetEleOrder(Domain, 1) |= Content;
			ServicePackFunction(Domain, Pkg);
			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
			ReleaseElementFunction(EmptyElement, Domain);
		}

		void SvcStrPkg(const char* S, unsigned int Len, Element& Pkg)
		{
			Element C;
			MakeBytes(S, Len + 1, C);
			SvcPack(3, C, Pkg);
			ReleaseElementFunction(EmptyElement, C);
		}

		void SvcStrPkgN(const std::string& S, Element& Pkg)
		{
			Element C;
			MakeBytes(S.c_str(), (unsigned int)S.size() + 1, C);
			SvcPack(3, C, Pkg);
			ReleaseElementFunction(EmptyElement, C);
		}

		void SvcUIntPkg(unsigned int V, Element& Pkg)
		{
			Element C;
			MakeUInt(V, C);
			SvcPack(2, C, Pkg);
			ReleaseElementFunction(EmptyElement, C);
		}

		void SvcBoolPkg(bool V, Element& Pkg)
		{
			Element C;
			MakeBool(V, C);
			SvcPack(1, C, Pkg);
			ReleaseElementFunction(EmptyElement, C);
		}

		void SvcEmptyPkg(Element& Pkg)
		{
			Element C;
			ZeroElementFunction(EmptyElement, C);
			SvcPack(0, C, Pkg);
		}

		void SvcPackPair(const char* Name, Element& ValPkg, Element& PairPkg)
		{
			Element NamePkg;
			SvcStrPkg(Name, (unsigned int)strlen(Name), NamePkg);
			Element PairOrder, U;
			MakeUInt(2, U);
			UIntNewElementOrderFunction(U, PairOrder);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(PairOrder, 0) &= NamePkg;
			if (ValPkg.KeySpace == nullptr) {
				// 空值 => TagEmpty 空包，避免序偶内嵌裸空 Element
				Element EP;
				NewOrderedPairFunction(EmptyElement, EP);
				MakeUInt(TagEmpty, GetEleOrder(EP, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(EP, 1));
				GetEleOrder(PairOrder, 1) &= EP;
			}
			else {
				GetEleOrder(PairOrder, 1) &= ValPkg;
			}
			SvcPack(4, PairOrder, PairPkg);
			ReleaseElementFunction(EmptyElement, PairOrder);
		}

		void SvcArrPkg(std::vector<Element*>& Items, Element& Pkg)
		{
			Element Order, U;
			MakeUInt((unsigned int)Items.size(), U);
			UIntNewElementOrderFunction(U, Order);
			ReleaseElementFunction(EmptyElement, U);
			for (unsigned int I = 0; I < Items.size(); I++) {
				GetEleOrder(Order, I) &= *Items[I];
			}
			SvcPack(4, Order, Pkg);
			ReleaseElementFunction(EmptyElement, Order);
		}

		void SvcObjPkg(const std::vector<std::pair<const char*, Element*>>& Fields, Element& Pkg)
		{
			std::vector<Element*> Pairs;
			std::vector<Element> PairStore(Fields.size());
			for (unsigned int I = 0; I < Fields.size(); I++) {
				SvcPackPair(Fields[I].first, *Fields[I].second, PairStore[I]);
				Pairs.push_back(&PairStore[I]);
			}
			Element Arr;
			SvcArrPkg(Pairs, Arr);
			Pkg &= Arr;
			for (unsigned int I = 0; I < PairStore.size(); I++) {
				ReleaseElementFunction(EmptyElement, PairStore[I]);
			}
		}

		// GBK → UTF-8（KRS ShowStream 落盘为 GBK 流，前端按 UTF-8 显示）
		static bool LooksLikeUtf8(const char* Data, unsigned int Size)
		{
			for (unsigned int I = 0; I < Size; I++) {
				unsigned char C = (unsigned char)Data[I];
				if (C < 0x80) continue;
				unsigned int Need = 0;
				if ((C & 0xE0) == 0xC0) Need = 1;
				else if ((C & 0xF0) == 0xE0) Need = 2;
				else if ((C & 0xF8) == 0xF0) Need = 3;
				else return false;
				if (I + Need >= Size) return false;
				for (unsigned int J = 1; J <= Need; J++) {
					if (((unsigned char)Data[I + J] & 0xC0) != 0x80) return false;
				}
				I += Need;
			}
			return true;
		}

		std::string GbkToUtf8(const char* Data, unsigned int Size)
		{
			if (Data == nullptr || Size == 0) {
				return std::string();
			}
			while (Size > 0 && Data[Size - 1] == 0) {
				Size--;
			}
			if (Size == 0) {
				return std::string();
			}
			int WLen = MultiByteToWideChar(936, 0, Data, (int)Size, nullptr, 0);
			if (WLen <= 0) {
				return std::string(Data, Data + Size);
			}
			std::wstring W((size_t)WLen, 0);
			MultiByteToWideChar(936, 0, Data, (int)Size, &W[0], WLen);
			int ULen = WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WLen,
				nullptr, 0, nullptr, nullptr);
			std::string Out((size_t)ULen, 0);
			WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WLen,
				&Out[0], ULen, nullptr, nullptr);
			return Out;
		}

		// è´¨æå­èå¯è½æ¯ utf-8ï¼åç«¯åå¥ï¼æ gbkï¼è½çæ§æ°æ®ï¼ï¼ææ utf-8 ç´éï¼å¦å gbk è½¬ç ã
		std::string TextToUtf8(const char* Data, unsigned int Size)
		{
			if (Data == nullptr || Size == 0) return std::string();
			while (Size > 0 && Data[Size - 1] == 0) Size--;
			if (Size == 0) return std::string();
			if (LooksLikeUtf8(Data, Size)) return std::string(Data, Data + Size);
			return GbkToUtf8(Data, Size);
		}
	}

	// 按语境SI在 EES[EESSubEES] 中定位 SuperIndexSubEES 项，未命中返回 nullptr。
	Element* SvcFindSubEES(Element& EES, unsigned int CtxUInt, Element& UIntE)
	{
		Element& SubTable = GetEleOrder(EES, EES_Base_Struct::EESSubEES);
		if (SubTable.KeySpace == nullptr) {
			return nullptr;
		}
		for (unsigned int midI = 0; midI < GetEleOrderSize(SubTable); midI++) {
			Element& It = GetEleOrder(SubTable, midI);
			if (!ElementOrderSetTest(It, ElementOrderSet) ||
				GetEleOrderSize(It) <= EES_Base_Struct::SubEESEle ||
				!SuperIndexSetTest(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), SuperIndexSet)) {
				continue;
			}
			SuperIndexToUIntFunction(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), UIntE);
			if (GetUIntElement(UIntE) == CtxUInt) {
				return &It;
			}
		}
		return nullptr;
	}

	// 收集 EES 中全部已挂载对象超索引（遍历各 SuperIndexSubEES 语境页表
	// {SI,引用,标记} 槽）。质料的"超索引"判定以此集合为准——双射解码对任意
	// 1–4 字节均产出数值，短文本/UInt 字段会被误当成引用，只有目标对象
	// 真实挂载时才算有效引用。
	void SvcCollectMountedSIs(Element& EES, Element& UIntE,
		std::unordered_set<unsigned int>& Out)
	{
		Element& SubTable = GetEleOrder(EES, EES_Base_Struct::EESSubEES);
		if (SubTable.KeySpace == nullptr) {
			return;
		}
		for (unsigned int midI = 0; midI < GetEleOrderSize(SubTable); midI++) {
			Element& It = GetEleOrder(SubTable, midI);
			if (!ElementOrderSetTest(It, ElementOrderSet) ||
				GetEleOrderSize(It) <= EES_Base_Struct::SubEESEle) {
				continue;
			}
			Element& SubEle = GetEleOrder(It, EES_Base_Struct::SubEESEle);
			if (!ElementOrderSetTest(SubEle, ElementOrderSet) ||
				GetEleOrderSize(SubEle) <= SuperIndexSubEES_Struct::SEES_SI_Parameter) {
				continue;
			}
			Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
			if (!ElementOrderSetTest(SISP, ElementOrderSet) ||
				GetEleOrderSize(SISP) <= SuperIndexSubEES_Struct::SEES_SI_End ||
				!UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize), UIntSet) ||
				!UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End), UIntSet)) {
				continue;
			}
			unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
			unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
			Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
			unsigned int PageCount = GetEleOrderSize(Pages);
			if (PageSize == 0 || !ElementOrderSetTest(Pages, ElementOrderSet)) {
				continue;
			}
			for (unsigned int ObjI = 0; ObjI < Total; ObjI++) {
				unsigned int PageIdx = ObjI / PageSize;
				if (PageIdx >= PageCount) break;
				Element& Page = GetEleOrder(Pages, PageIdx);
				unsigned int SlotSI = (ObjI % PageSize) * 3;
				if (SlotSI >= GetEleOrderSize(Page)) break;
				Element& ObjSI = GetEleOrder(Page, SlotSI);
				if (ObjSI.KeySpace == nullptr || ObjSI.Size == 0 || ObjSI.Size > 4) {
					continue;
				}
				if (SuperIndexToUIntFunction(ObjSI, UIntE)) {
					Out.insert(GetUIntElement(UIntE));
				}
			}
		}
	}

	// 仅收集指定语境 CtxUInt 子检索器内已挂载的对象超索引（0基知识库隔离判定用）。
	void SvcCollectContextMountedSIs(Element& EES, unsigned int CtxUInt,
		Element& UIntE, std::unordered_set<unsigned int>& Out)
	{
		Element* Sub = SvcFindSubEES(EES, CtxUInt, UIntE);
		if (Sub == nullptr) return;
		Element& SubEle = GetEleOrder(*Sub, EES_Base_Struct::SubEESEle);
		if (!ElementOrderSetTest(SubEle, ElementOrderSet) ||
			GetEleOrderSize(SubEle) <= SuperIndexSubEES_Struct::SEES_SI_Parameter) {
			return;
		}
		Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
		if (!ElementOrderSetTest(SISP, ElementOrderSet) ||
			GetEleOrderSize(SISP) <= SuperIndexSubEES_Struct::SEES_SI_End ||
			!UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize), UIntSet) ||
			!UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End), UIntSet)) {
			return;
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
		unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
		Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
		unsigned int PageCount = GetEleOrderSize(Pages);
		if (PageSize == 0 || !ElementOrderSetTest(Pages, ElementOrderSet)) return;
		for (unsigned int ObjI = 0; ObjI < Total; ObjI++) {
			unsigned int PageIdx = ObjI / PageSize;
			if (PageIdx >= PageCount) break;
			Element& Page = GetEleOrder(Pages, PageIdx);
			unsigned int SlotSI = (ObjI % PageSize) * 3;
			if (SlotSI >= GetEleOrderSize(Page)) break;
			Element& ObjSI = GetEleOrder(Page, SlotSI);
			if (!SuperIndexSetTest(ObjSI, SuperIndexSet) ||
				ObjSI.KeySpace == nullptr || ObjSI.Size == 0 || ObjSI.Size > 4) {
				continue;
			}
			if (SuperIndexToUIntFunction(ObjSI, UIntE)) {
				Out.insert(GetUIntElement(UIntE));
			}
		}
	}

	// 统一判定意向性序偶 (Q, Mat) 的质料是否为对象超索引引用（支持 0基 1..4 字节本库引用与 [0x02000000, 0x03000000) 跨库代理符号）。
	static bool SvcDetectMaterialSI(Element& EES, unsigned int CtxUInt,
		unsigned int ObjUInt, unsigned int Q, Element& Mat, Element& UIntE,
		const std::unordered_set<unsigned int>& LocalMountedSI,
		unsigned int& OutValU, unsigned int& OutRefKrsU, unsigned int& OutRefObjU)
	{
		OutValU = 0; OutRefKrsU = 0; OutRefObjU = 0;
		if (Mat.KeySpace == nullptr || Mat.Size == 0 || Mat.Size > 4) return false;

		unsigned int QBase = (ObjUInt >= 0x10000u) ? (ObjUInt & 0xFFFF0000u) : 0u;
		unsigned int RelQ = (Q >= QBase && Q < QBase + 0x10000u) ? (Q - QBase) : 0xFFFFFFFFu;
		// 结构性非SI质性（CannedData/ShowStream/源码与参数文件/节点数）绝不按 SI 解析
		if (RelQ == 2u || RelQ == 4u || RelQ == 9u || RelQ == 10u || RelQ == 11u || RelQ == 25u) {
			return false;
		}
		if (ObjUInt >= 0x10000u && (Q == 66170u || Q == 66171u || (Q >= 66226u && Q <= 66233u))) {
			return false;
		}
		if (Q >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
			Q < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd) {
			unsigned int QK = 0, QO = 0;
			if (CoreKRSResolveCrossSymbolInContext(EES, CtxUInt, Q, QK, QO)) {
				if (QK == 65536u && (QO == 65538u || QO == 65540u || QO == 66170u || QO == 66171u ||
					(QO >= 66226u && QO <= 66233u))) return false;
				if (QK == 65791u && QO >= 31u && QO <= 34u) return false;
			}
		}
		// 排除带 NUL 结尾的纯可见 ASCII 短字符串（如 "1\0"、"+\0"）
		if (Mat.Size >= 2 && (unsigned char)Mat.KeySpace[Mat.Size - 1] == 0u) {
			bool AllAscii = true;
			for (unsigned int Bi = 0; Bi + 1 < Mat.Size; ++Bi) {
				unsigned char Ch = (unsigned char)Mat.KeySpace[Bi];
				if (Ch < 0x20u || Ch >= 0x7Fu) { AllAscii = false; break; }
			}
			if (AllAscii) return false;
		}
		if (!SuperIndexToUIntFunction(Mat, UIntE)) return false;
		unsigned int V = GetUIntElement(UIntE);
		{
			Element Canon;
			UIntToSuperIndexFunction(UIntE, Canon);
			bool Exact = (Canon.KeySpace != nullptr && Canon.Size == Mat.Size &&
				memcmp(Canon.KeySpace, Mat.KeySpace, Mat.Size) == 0);
			ReleaseElementFunction(EmptyElement, Canon);
			if (!Exact) return false;
		}
		// 1) 跨库代理符号 [0x02000000, 0x03000000)
		if (V >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
			V < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd) {
			unsigned int TK = 0, TO = 0;
			if (CoreKRSResolveCrossSymbolInContext(EES, CtxUInt, V, TK, TO)) {
				OutValU = V;
				OutRefKrsU = TK;
				OutRefObjU = TO;
				return true;
			}
			return false;
		}
		// 2) 本库已挂载对象（0基库排除 0..3 存储头对象，以及对象 4 上的 {38 -> 77/0} 结构标记）
		if (ObjUInt == 4u && RelQ == 38u && (V == 77u || V == 0u)) return false;
		unsigned int MinLocal = (ObjUInt >= 0x10000u) ? 0x10000u : 4u;
		if (V >= MinLocal && V != ObjUInt && LocalMountedSI.find(V) != LocalMountedSI.end()) {
			OutValU = V;
			return true;
		}
		return false;
	}

	// 统计语境 SubEES 中已占用对象项数（页内每对象3槽，槽0=SI）。
	void SvcStatSubEESObjects(unsigned int CtxUInt, Element& EES, Element& UIntE,
		unsigned int& Count, unsigned int& Bytes)
	{
		Element* Sub = SvcFindSubEES(EES, CtxUInt, UIntE);
		Count = 0; Bytes = 0;
		if (Sub == nullptr) {
			return;
		}
		Element& SubEle = GetEleOrder(*Sub, EES_Base_Struct::SubEESEle);
		// 仅受理 SuperIndexSubEES 型（Parameter 序 ≥7 槽且 PageSize/End/LazySize 均为 UInt）；
		// EESSubEES 表混有 8Bit 等其他子检索器类型，结构不兼容者必须跳过。
		if (!ElementOrderSetTest(SubEle, ElementOrderSet) ||
			GetEleOrderSize(SubEle) <= SuperIndexSubEES_Struct::SEES_SI_Parameter ||
			!ElementOrderSetTest(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), ElementOrderSet) ||
			GetEleOrderSize(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter)) <= SuperIndexSubEES_Struct::SEES_SI_LazySize ||
			!UIntSetTest(GetEleOrder(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), SuperIndexSubEES_Struct::SEES_SI_PageSize), UIntSet) ||
			!UIntSetTest(GetEleOrder(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), SuperIndexSubEES_Struct::SEES_SI_End), UIntSet) ||
			!UIntSetTest(GetEleOrder(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), SuperIndexSubEES_Struct::SEES_SI_LazySize), UIntSet)) {
			return;
		}
		Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
		unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
		unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
		Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
		unsigned int PageCount = GetEleOrderSize(Pages);
		if (PageSize == 0 || !ElementOrderSetTest(Pages, ElementOrderSet)) {
			return;
		}
		// 语境SI元素 + 读域（对象本体经三级翻译取出以量取序偶表字节）
		Element CtxSIEle;
		GetUIntElement(UIntE) = CtxUInt;
		UIntToSuperIndexFunction(UIntE, CtxSIEle);
		Element Para3;
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, Para3);
		GetEleOrder(Para3, 0) |= CtxSIEle;
		GetEleOrder(Para3, 2) |= EES;

		for (unsigned int midI = 0; midI < Total; midI++) {
			unsigned int PageIdx = midI / PageSize;
			if (PageIdx >= PageCount) break;
			Element& Page = GetEleOrder(Pages, PageIdx);
			unsigned int SlotSI = (midI % PageSize) * 3;
			if (!ElementOrderSetTest(Page, ElementOrderSet) || SlotSI >= GetEleOrderSize(Page)) break;
			Element& ObjSI = GetEleOrder(Page, SlotSI);
			if (!SuperIndexSetTest(ObjSI, SuperIndexSet)) continue;
			Count++;
			try {
				Element ObjEle;
				GetEleOrder(Para3, 1) |= ObjSI;
				ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
				if (ElementOrderSetTest(ObjEle, ElementOrderSet) &&
					GetEleOrderSize(ObjEle) >= 1 &&
					ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
					Bytes += GetEleOrder(ObjEle, 0).Size;
				}
				else {
					Bytes += ObjEle.Size;
				}
				ZeroElementFunction(EmptyElement, ObjEle);		// borrowed view
			}
			catch (Element&) {
			}
		}
		ReleaseElementFunction(EmptyElement, Para3);
		ReleaseElementFunction(EmptyElement, CtxSIEle);
	}
	// Domain = {CoreKRSManager, CoreKRSDictionaries, 内核语境SI, EES}
	// 遍历管理器登记项：键SI → 内核语境读入口对象 ShowStream 得名，
	// 字典语境槽判挂载并取语境SI，依赖序列入 depends——
	// 数据全部来自已装载内核状态，非文件扫描。
	bool ServiceKBaseListFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		using namespace CoreKRSManager_Struct;

		Element& Manager = GetEleOrder(Domain, 0);
		Element& Dictionaries = GetEleOrder(Domain, 1);
		Element& CoreCtx = GetEleOrder(Domain, 2);
		Element& EES = GetEleOrder(Domain, 3);

		Element UIntE, ShowSI;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = IntentionalitySuperIndex::ISIOffset +
			IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntE, ShowSI);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
			Manager, CoreKRSM_Parameter), CoreKRSM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));

		unsigned int Count = 0;
		for (unsigned int midI = 0; midI < End; midI++) {
			Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
			if (!NullElementSetTest(Slot, NullElementSet)) {
				Count++;
			}
		}


		Element List;
		GetUIntElement(UIntE) = Count + 1;
		UIntNewElementOrderFunction(UIntE, List);

		Element ParaOrder, ParaPair;
		GetUIntElement(UIntE) = 3;
		UIntNewElementOrderFunction(UIntE, ParaOrder);
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Out = 0;
		// 内核知识库条目：Domain[2]=内核语境SI，kind=kernel，恒 mounted。
		{
			unsigned int CoreUInt = 0;
			if (SuperIndexSetTest(CoreCtx, SuperIndexSet)) {
				SuperIndexToUIntFunction(CoreCtx, UIntE);
				CoreUInt = GetUIntElement(UIntE);
			}
			Element IdP, NameP, KindP, MountP, CtxP, ObjP, DepP, SysP, SzP, Entry;
			SvcUIntPkg(CoreUInt, IdP);
			SvcStrPkgN(std::string((const char*)u8"系统内核知识库"), NameP);
			SvcStrPkg("units", 5, KindP);
			SvcBoolPkg(true, MountP);
			SvcUIntPkg(CoreUInt, CtxP);
			unsigned int CoreCnt = 0, CoreBytes = 0;
			SvcStatSubEESObjects(CoreUInt, EES, UIntE, CoreCnt, CoreBytes);
			SvcUIntPkg(CoreCnt, ObjP);
			SvcUIntPkg(CoreBytes, SzP);
			std::vector<Element*> NoDep;
			SvcArrPkg(NoDep, DepP);
			SvcBoolPkg(true, SysP);
			SvcObjPkg({ {"id",&IdP},{"name",&NameP},{"kind",&KindP},
				{"mounted",&MountP},{"context",&CtxP},{"objects",&ObjP},
				{"totalSize",&SzP},{"depends",&DepP},{"system",&SysP} }, Entry);
			GetEleOrder(List, Out++) &= Entry;
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, NameP);
			ReleaseElementFunction(EmptyElement, KindP);
			ReleaseElementFunction(EmptyElement, MountP);
			ReleaseElementFunction(EmptyElement, CtxP);
			ReleaseElementFunction(EmptyElement, ObjP);
			ReleaseElementFunction(EmptyElement, SzP);
			ReleaseElementFunction(EmptyElement, DepP);
			ReleaseElementFunction(EmptyElement, SysP);
		}
		for (unsigned int midI = 0; midI < End; midI++) {
			Element& KeySI = GetEleOrder(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
			if (NullElementSetTest(KeySI, NullElementSet)) {
				continue;
			}

			SuperIndexToUIntFunction(KeySI, UIntE);
			unsigned int KeyUInt = GetUIntElement(UIntE);
			std::string Name;
			try {
				Element ObjEle;
				GetEleOrder(ParaOrder, 0) |= CoreCtx;
				GetEleOrder(ParaOrder, 1) |= KeySI;
				GetEleOrder(ParaOrder, 2) |= EES;
				ReadElementEnvironmentSearcherFunction(ParaOrder, ObjEle);
				Element Idx;
				NewUIntElementFunction(EmptyElement, Idx);
				GetEleOrder(ParaPair, 0) |= ShowSI;
				GetEleOrder(ParaPair, 1) |= ObjEle;
				SelectIntentionalityObjectFunction(ParaPair, Idx);
				if (GetUIntElement(Idx) != UINT_MAX) {
					Element Mat;
					GetEleOrder(ParaPair, 0) |= Idx;
					ReadIntentionalityObjectFunction(ParaPair, Mat);
					if (Mat.KeySpace != nullptr && Mat.Size > 0) {
						Name = TextToUtf8(Mat.KeySpace, Mat.Size);
					}
					ZeroElementFunction(EmptyElement, Mat);
				}
				ReleaseElementFunction(EmptyElement, Idx);
				ZeroElementFunction(EmptyElement, ObjEle);	// borrowed view: never release
			}
			catch (Element&) {
			}

						// 数据化登记项无入口对象：名从登记字典 StartupInfo 记录取
			// （KRIR 0x01 名域，GBK\0）。
			if (Name.empty()) {
				try {
					Element RecView;
					GetEleOrder(ParaPair, 0) |= KeySI;
					GetEleOrder(ParaPair, 1) |= Dictionaries;
					ReadCoreKRSDictionariesStartupInfoFunction(ParaPair, RecView);
					if (!NullElementSetTest(RecView, NullElementSet) &&
						RecView.KeySpace != nullptr && RecView.Size > 8 &&
						memcmp(RecView.KeySpace, "KRIR", 4) == 0) {
						unsigned int Fields = *(unsigned short*)(RecView.KeySpace + 6);
						unsigned int Off = 8;
						for (unsigned int midF = 0; midF < Fields &&
							Off + 5 <= RecView.Size; midF++) {
							unsigned char Tag = (unsigned char)RecView.KeySpace[Off];
							unsigned int Len = *(unsigned int*)(RecView.KeySpace + Off + 1);
							Off += 5;
							if (Off + Len > RecView.Size) break;
							if (Tag == 0x01 && Len != 0) {
								Name = TextToUtf8(RecView.KeySpace + Off, Len);
								break;
							}
							Off += Len;
						}
					}
					ZeroElementFunction(EmptyElement, RecView);
				}
				catch (Element&) {
				}
			}

			bool Mounted = false;
			unsigned int CtxUInt = 0;
			Element CtxSlot;
			try {
				GetEleOrder(ParaPair, 0) |= KeySI;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesContextFunction(ParaPair, CtxSlot);
				if (!NullElementSetTest(CtxSlot, NullElementSet) &&
					SuperIndexSetTest(CtxSlot, SuperIndexSet)) {
					SuperIndexToUIntFunction(CtxSlot, UIntE);
					CtxUInt = GetUIntElement(UIntE);
					Mounted = true;
				}
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, CtxSlot);

			Element DepView;
			Element DepP;
			{
				std::vector<Element*> DepEles;
				std::vector<Element> DepStore;
				try {
					GetEleOrder(ParaPair, 0) |= KeySI;
					GetEleOrder(ParaPair, 1) |= Dictionaries;
					ReadCoreKRSDictionariesDependFunction(ParaPair, DepView);
					if (ElementOrderSetTest(DepView, ElementOrderSet)) {
						DepStore.resize(GetEleOrderSize(DepView));
						for (unsigned int D = 0; D < GetEleOrderSize(DepView); D++) {
							Element& DepSI = GetEleOrder(DepView, D);
							if (SuperIndexSetTest(DepSI, SuperIndexSet)) {
								SuperIndexToUIntFunction(DepSI, UIntE);
								SvcUIntPkg(GetUIntElement(UIntE), DepStore[D]);
								DepEles.push_back(&DepStore[D]);
							}
						}
					}
				}
				catch (Element&) {
				}
				ZeroElementFunction(EmptyElement, DepView);
				SvcArrPkg(DepEles, DepP);
				for (auto& DE : DepStore) {
					ReleaseElementFunction(EmptyElement, DE);
				}
			}

			Element IdP, NameP, KindP, MountP, CtxP, ObjP, SzP, Entry;
			SvcUIntPkg(KeyUInt, IdP);
			SvcStrPkgN(Name, NameP);
			SvcStrPkg("units", 5, KindP);
			SvcBoolPkg(Mounted, MountP);
			if (Mounted) {
				SvcUIntPkg(CtxUInt, CtxP);
			}
			else {
				SvcEmptyPkg(CtxP);
			}
			// 挂载时统计语境内实际占用对象数；未挂载为 0。
			unsigned int ObjCnt = 0, ObjBytes = 0;
			if (Mounted) SvcStatSubEESObjects(CtxUInt, EES, UIntE, ObjCnt, ObjBytes);
			SvcUIntPkg(ObjCnt, ObjP);
			SvcUIntPkg(ObjBytes, SzP);
			SvcObjPkg({ {"id",&IdP},{"name",&NameP},{"kind",&KindP},
				{"mounted",&MountP},{"context",&CtxP},{"objects",&ObjP},
				{"totalSize",&SzP},{"depends",&DepP} }, Entry);
			GetEleOrder(List, Out++) &= Entry;
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, NameP);
			ReleaseElementFunction(EmptyElement, KindP);
			ReleaseElementFunction(EmptyElement, MountP);
			ReleaseElementFunction(EmptyElement, CtxP);
			ReleaseElementFunction(EmptyElement, ObjP);
			ReleaseElementFunction(EmptyElement, SzP);
			ReleaseElementFunction(EmptyElement, DepP);
		}

		SvcPack(4, List, Range);
		ReleaseElementFunction(EmptyElement, List);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, ShowSI);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {语境SI UInt元素, EES元素}
	// EES[EESSubEES] 按语境SI定位 SuperIndexSubEES 项；页内每对象3槽
	// {SI, 引用, 标记}——SI槽直读，对象本体经 ReadElementEnvironmentSearcher
	// ({语境SI,对象SI,EES}) 三级翻译；质性序偶表里 SI 质料 → refs。
	bool ServiceKBaseObjectsFunction(Element& Domain, Element& Range)
	{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		using namespace EES_Base_Struct;

		unsigned int CtxUInt = GetUIntElement(GetEleOrder(Domain, 0));
		Element& EES = GetEleOrder(Domain, 1);

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);

		// 定位语境对应的子检索器项 {SubEESSuperIndex, SubEESEle, SubEESMap}
		Element* Sub = SvcFindSubEES(EES, CtxUInt, UIntE);

		// 语境SI的SuperIndex元素（ReadElementEnvironmentSearcher 的 Domain[0]）
		Element CtxSIEle;
		GetUIntElement(UIntE) = CtxUInt;
		UIntToSuperIndexFunction(UIntE, CtxSIEle);

		std::vector<Element> Store;
		std::unordered_set<unsigned int> MountedSI;
		SvcCollectContextMountedSIs(EES, CtxUInt, UIntE, MountedSI);
		if (Sub != nullptr) {
			// SuperIndexSubEES 元素布局（3 槽）：{SI, PageOrder, Parameter}
			// Parameter = {Occupied, Asc, PageSize, ExpandPage, RetainPage, End, LazySize}
			// 对象总数 = Parameter[SEES_SI_End]；每对象占 3 槽 {SI, 引用, 标记}
			Element& SubEle = GetEleOrder(*Sub, SubEESEle);
			if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
				GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter &&
				GetEleOrderSize(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter)) > SuperIndexSubEES_Struct::SEES_SI_End) {
				Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
				unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
				unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
				Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
				unsigned int PageCount = GetEleOrderSize(Pages);
				if (PageSize > 0 && ElementOrderSetTest(Pages, ElementOrderSet)) {
					Element Para3;
					GetUIntElement(UIntE) = 3;
					UIntNewElementOrderFunction(UIntE, Para3);
					Element ParaOrder;
					GetUIntElement(UIntE) = 2;
					UIntNewElementOrderFunction(UIntE, ParaOrder);

					for (unsigned int midI = 0; midI < Total; midI++) {
						unsigned int PageIdx = midI / PageSize;
						if (PageIdx >= PageCount) break;
						Element& Page = GetEleOrder(Pages, PageIdx);
						unsigned int SlotSI = (midI % PageSize) * 3;
						if (SlotSI >= GetEleOrderSize(Page)) break;
						Element& ObjSI = GetEleOrder(Page, SlotSI);
						if (!SuperIndexSetTest(ObjSI, SuperIndexSet) ||
							ObjSI.KeySpace == nullptr || ObjSI.Size == 0) {
							continue;	// 登出残留空槽
						}
						SuperIndexToUIntFunction(ObjSI, UIntE);
						unsigned int SI = GetUIntElement(UIntE);

						std::string Name;
						std::vector<unsigned int> Refs;
						unsigned int ObjSize = 0;
						try {
							Element ObjEle;
							GetEleOrder(Para3, 0) |= CtxSIEle;
							GetEleOrder(Para3, 1) |= ObjSI;
							GetEleOrder(Para3, 2) |= EES;
							ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
							ObjSize = ObjEle.Size;
							if (ElementOrderSetTest(ObjEle, ElementOrderSet) && GetEleOrderSize(ObjEle) >= 1 &&
								    ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
							    ObjSize = GetEleOrder(ObjEle, 0).Size;
							}
							if (ElementOrderSetTest(ObjEle, ElementOrderSet) &&
								GetEleOrderSize(ObjEle) >= 1 &&
								ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
								Element& PairTable = GetEleOrder(ObjEle, 0);
								for (unsigned int P = 0; P < GetEleOrderSize(PairTable); P++) {
									Element& Pr = GetEleOrder(PairTable, P);
									if (!ElementOrderSetTest(Pr, ElementOrderSet) || GetEleOrderSize(Pr) < 2) continue;
									Element& QS = GetEleOrder(Pr, 0);
									if (QS.KeySpace == nullptr || QS.Size == 0 || QS.Size > 4) continue;
									if (!SuperIndexToUIntFunction(QS, UIntE)) continue;
									unsigned int Q = GetUIntElement(UIntE);
									Element& MatRef = GetEleOrder(Pr, 1);
									unsigned int RefV = 0, RefKrs = 0, RefObj = 0;
									if (SvcDetectMaterialSI(EES, CtxUInt, SI, Q, MatRef, UIntE,
										MountedSI, RefV, RefKrs, RefObj)) {
										Refs.push_back(RefV);
									}
								}
							}
							Element Idx, ShowSI;
							NewUIntElementFunction(EmptyElement, Idx);
							GetUIntElement(UIntE) = (SI >= 0x10000u ? (SI & 0xFFFF0000u) : 0u) +
								IntentionalitySuperIndex::ShowStream;
							UIntToSuperIndexFunction(UIntE, ShowSI);
							GetEleOrder(ParaOrder, 0) |= ShowSI;
							GetEleOrder(ParaOrder, 1) |= ObjEle;
							SelectIntentionalityObjectFunction(ParaOrder, Idx);
							if (GetUIntElement(Idx) != UINT_MAX) {
								Element Mat;
								GetEleOrder(ParaOrder, 0) |= Idx;
								ReadIntentionalityObjectFunction(ParaOrder, Mat);
								if (Mat.KeySpace != nullptr && Mat.Size > 0) {
									Name = TextToUtf8(Mat.KeySpace, Mat.Size);
								}
								ZeroElementFunction(EmptyElement, Mat);
							}
							ReleaseElementFunction(EmptyElement, Idx);
							ReleaseElementFunction(EmptyElement, ShowSI);
							ZeroElementFunction(EmptyElement, ObjEle);	// borrowed view: never release
						}
						catch (Element&) {
						}

						Element SiP, NmP, RfP, SzP, Entry;
						SvcUIntPkg(SI, SiP);
						SvcStrPkgN(Name, NmP);
						SvcUIntPkg(ObjSize, SzP);
						{
							std::vector<Element*> RefEles;
							std::vector<Element> RefStore(Refs.size());
							for (size_t R = 0; R < Refs.size(); R++) {
								SvcUIntPkg(Refs[R], RefStore[R]);
								RefEles.push_back(&RefStore[R]);
							}
							SvcArrPkg(RefEles, RfP);
							for (auto& RE : RefStore) {
								ReleaseElementFunction(EmptyElement, RE);
							}
						}
						SvcObjPkg({ {"si",&SiP},{"name",&NmP},{"size",&SzP},{"refs",&RfP} }, Entry);
						Store.push_back(Entry);
						ReleaseElementFunction(EmptyElement, SiP);
						ReleaseElementFunction(EmptyElement, NmP);
						ReleaseElementFunction(EmptyElement, SzP);
						ReleaseElementFunction(EmptyElement, RfP);
					}
					ReleaseElementFunction(EmptyElement, ParaOrder);
					ReleaseElementFunction(EmptyElement, Para3);
				}
			}
		}
		ReleaseElementFunction(EmptyElement, CtxSIEle);

		std::vector<Element*> Items;
		for (auto& E : Store) {
			Items.push_back(&E);
		}
		SvcArrPkg(Items, Range);
		for (auto& E : Store) {
			ReleaseElementFunction(EmptyElement, E);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {EES, 内核语境SI}：遍历 EES[EESSubEES] 全部子检索器项，
	// 输出真实语境注册表 [{si,type,name,objects,totalSize,system,params}]。
	// params 截断为前 24 个占用对象SI（避免大语境载荷膨胀）。

	// ServiceKBaseObject：Domain = {语境SI UInt, 对象SI UInt, EES}；
	// Range = TagOrder 对象包 {si,name,size,pairs:[{q:uint,t:"si"|"bytes",v}]}——
	// 单对象序偶全表读，供前端编辑视图与提交链 diff 使用。
	bool ServiceKBaseObjectFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		unsigned int CtxUInt = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int ObjUInt = GetUIntElement(GetEleOrder(Domain, 1));
		Element& EES = GetEleOrder(Domain, 2);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element CtxSIEle, ObjSIEle;
		GetUIntElement(UIntElement) = CtxUInt;
		UIntToSuperIndexFunction(UIntElement, CtxSIEle);
		GetUIntElement(UIntElement) = ObjUInt;
		UIntToSuperIndexFunction(UIntElement, ObjSIEle);

		Element Para3;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Para3);

		Element ObjEle;
		ZeroElementFunction(EmptyElement, ObjEle);
		GetEleOrder(Para3, 0) |= CtxSIEle;
		GetEleOrder(Para3, 1) |= ObjSIEle;
		GetEleOrder(Para3, 2) |= EES;
		try {
			ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
		}
		catch (Element&) {
			ZeroElementFunction(EmptyElement, ObjEle);
		}

		std::string Name;
		unsigned int ObjSize = ObjEle.Size;
		std::vector<Element> PairStore;
		std::unordered_set<unsigned int> MountedSI;
		SvcCollectContextMountedSIs(EES, CtxUInt, UIntElement, MountedSI);
		if (ObjEle.KeySpace != nullptr &&
			ElementOrderSetTest(ObjEle, ElementOrderSet) &&
			GetEleOrderSize(ObjEle) >= 1 &&
			ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
			ObjSize = GetEleOrder(ObjEle, 0).Size;
			Element& PairTable = GetEleOrder(ObjEle, 0);
			for (unsigned int P = 0; P < GetEleOrderSize(PairTable); P++) {
				Element& Pr = GetEleOrder(PairTable, P);
				if (!ElementOrderSetTest(Pr, ElementOrderSet) ||
					GetEleOrderSize(Pr) < 2) {
					continue;
				}
				Element& QS = GetEleOrder(Pr, 0);
				if (QS.KeySpace == nullptr || QS.Size == 0 || QS.Size > 4) {
					continue;
				}
				SuperIndexToUIntFunction(QS, UIntElement);
				unsigned int Q = GetUIntElement(UIntElement);
				Element& Mat = GetEleOrder(Pr, 1);

				unsigned int LocalShowQ = (ObjUInt >= 0x10000u ? (ObjUInt & 0xFFFF0000u) : 0u) +
					IntentionalitySuperIndex::ShowStream;
				if (Q == LocalShowQ &&
					Mat.KeySpace != nullptr && Mat.Size > 0) {
					Name = TextToUtf8(Mat.KeySpace, Mat.Size);
				}

				unsigned int QKrsU = 0, QTargetU = 0;
				bool HasQCross = (Q >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
					Q < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd) &&
					CoreKRSResolveCrossSymbolInContext(EES, CtxUInt, Q, QKrsU, QTargetU);

				Element QP, MP, It;
				SvcUIntPkg(Q, QP);
				unsigned int RefV = 0, RefKrsU = 0, RefObjU = 0;
				bool MatIsSI = SvcDetectMaterialSI(EES, CtxUInt, ObjUInt, Q, Mat,
					UIntElement, MountedSI, RefV, RefKrsU, RefObjU);
				if (MatIsSI) {
					Element TP, VP;
					SvcStrPkgN("si", TP);
					SvcUIntPkg(RefV, VP);
					if (RefKrsU != 0) {
						Element RKP, RSP;
						SvcUIntPkg(RefKrsU, RKP);
						SvcUIntPkg(RefObjU, RSP);
						SvcObjPkg({ {"t",&TP},{"v",&VP},{"refKrs",&RKP},{"refSi",&RSP} }, MP);
						ReleaseElementFunction(EmptyElement, RKP);
						ReleaseElementFunction(EmptyElement, RSP);
					}
					else {
						SvcObjPkg({ {"t",&TP},{"v",&VP} }, MP);
					}
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				else {
					Element TP, VP;
					SvcStrPkgN("bytes", TP);
					Element C;
					GetUIntElement(UIntElement) =
						Mat.KeySpace != nullptr ? Mat.Size : 0;
					ResizeElementFunction(UIntElement, C);
					if (Mat.KeySpace != nullptr && Mat.Size > 0) {
						memcpy_s(C.KeySpace, C.Size, Mat.KeySpace, Mat.Size);
					}
					SvcPack(3, C, VP);
					ReleaseElementFunction(EmptyElement, C);
					SvcObjPkg({ {"t",&TP},{"v",&VP} }, MP);
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				if (HasQCross) {
					Element QKP, QTP;
					SvcUIntPkg(QKrsU, QKP);
					SvcUIntPkg(QTargetU, QTP);
					SvcObjPkg({ {"q",&QP},{"qKrs",&QKP},{"qTarget",&QTP},{"m",&MP} }, It);
					ReleaseElementFunction(EmptyElement, QKP);
					ReleaseElementFunction(EmptyElement, QTP);
				}
				else {
					SvcObjPkg({ {"q",&QP},{"m",&MP} }, It);
				}
				PairStore.push_back(It);
				ReleaseElementFunction(EmptyElement, QP);
				ReleaseElementFunction(EmptyElement, MP);
			}
		}

		Element SiP, NmP, SzP, PsP;
		SvcUIntPkg(ObjUInt, SiP);
		SvcStrPkgN(Name, NmP);
		SvcUIntPkg(ObjSize, SzP);
		{
			std::vector<Element*> Its;
			for (auto& E : PairStore) Its.push_back(&E);
			SvcArrPkg(Its, PsP);
		}
		SvcObjPkg({ {"si",&SiP},{"name",&NmP},{"size",&SzP},{"pairs",&PsP} }, Range);
		ReleaseElementFunction(EmptyElement, SiP);
		ReleaseElementFunction(EmptyElement, NmP);
		ReleaseElementFunction(EmptyElement, SzP);
		ReleaseElementFunction(EmptyElement, PsP);
		for (auto& E : PairStore) ReleaseElementFunction(EmptyElement, E);

		ZeroElementFunction(EmptyElement, ObjEle);	// 读视图
		ReleaseElementFunction(EmptyElement, Para3);
		ReleaseElementFunction(EmptyElement, CtxSIEle);
		ReleaseElementFunction(EmptyElement, ObjSIEle);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool ServiceInspectContextsFunction(Element& Domain, Element& Range)
	{
		using namespace EES_Base_Struct;

		Element& EES = GetEleOrder(Domain, 0);
		Element& CoreCtx = GetEleOrder(Domain, 1);

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		unsigned int CoreUInt = 0;
		if (SuperIndexSetTest(CoreCtx, SuperIndexSet)) {
			SuperIndexToUIntFunction(CoreCtx, UIntE);
			CoreUInt = GetUIntElement(UIntE);
		}

		std::vector<Element> Store;
		Element& SubTable = GetEleOrder(EES, EESSubEES);
		if (SubTable.KeySpace != nullptr) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(SubTable); midI++) {
				Element& It = GetEleOrder(SubTable, midI);
				if (!ElementOrderSetTest(It, ElementOrderSet) ||
					GetEleOrderSize(It) <= SubEESEle ||
					!SuperIndexSetTest(GetEleOrder(It, SubEESSuperIndex), SuperIndexSet)) {
					continue;
				}
				SuperIndexToUIntFunction(GetEleOrder(It, SubEESSuperIndex), UIntE);
				unsigned int CtxUInt = GetUIntElement(UIntE);
				if (CtxUInt == 0) continue;	// 空SI占位项不入注册表
				bool IsCore = (CtxUInt == CoreUInt);

				unsigned int Cnt = 0, Bytes = 0;
				SvcStatSubEESObjects(CtxUInt, EES, UIntE, Cnt, Bytes);

				// params：前 24 个占用槽的对象SI
				std::vector<Element> PStore;
				{
					Element& SubEle = GetEleOrder(It, SubEESEle);
					if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
						GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter) {
						Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
						if (ElementOrderSetTest(SISP, ElementOrderSet) &&
							GetEleOrderSize(SISP) > SuperIndexSubEES_Struct::SEES_SI_LazySize &&
							UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End), UIntSet)) {
							unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
							unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
							Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
							unsigned int PageCount = GetEleOrderSize(Pages);
							for (unsigned int O = 0; O < Total && PStore.size() < 24; O++) {
								unsigned int PI = O / PageSize;
								if (PageSize == 0 || PI >= PageCount) break;
								Element& Page = GetEleOrder(Pages, PI);
								unsigned int SlotSI = (O % PageSize) * 3;
								if (!ElementOrderSetTest(Page, ElementOrderSet) || SlotSI >= GetEleOrderSize(Page)) break;
								Element& ObjSI = GetEleOrder(Page, SlotSI);
								if (!SuperIndexSetTest(ObjSI, SuperIndexSet)) continue;
								SuperIndexToUIntFunction(ObjSI, UIntE);
								std::string SiStr = std::to_string(GetUIntElement(UIntE));
								Element NP, TP, VP, CP, FP, Pr;
								SvcStrPkgN(SiStr, NP);
								SvcStrPkg("SuperIndex", 10, TP);
								SvcStrPkgN(SiStr, VP);
								SvcStrPkgN(std::to_string(CtxUInt), CP);
								SvcStrPkg("SubEES", 6, FP);
								SvcObjPkg({ {"name",&NP},{"type",&TP},{"value",&VP},
									{"context",&CP},{"from",&FP} }, Pr);
								PStore.push_back(Pr);
								ReleaseOrderDeep(NP);
								ReleaseOrderDeep(TP);
								ReleaseOrderDeep(VP);
								ReleaseOrderDeep(CP);
								ReleaseOrderDeep(FP);
							}
						}
					}
				}

								// Context name via GBK byte arrays converted to UTF-8 at runtime:
				// keep the source pure ASCII so no source/execution charset mojibake can occur.
				static const unsigned char CoreCtxNameGbk[] = { 0xC4,0xDA,0xBA,0xCB,0xD3,0xEF,0xBE,0xB3 };
				static const unsigned char CtxNameGbk[] = { 0xD3,0xEF,0xBE,0xB3,0x20 };
				std::string CtxName = IsCore ? GbkToUtf8((const char*)CoreCtxNameGbk, sizeof(CoreCtxNameGbk)) :
					(GbkToUtf8((const char*)CtxNameGbk, sizeof(CtxNameGbk)) + std::to_string(CtxUInt));
				Element SiP, NmP, TpP, ObP, SzP, SyP, PaP, Entry;
				SvcUIntPkg(CtxUInt, SiP);
				SvcStrPkgN(CtxName, NmP);
				SvcStrPkg("SuperIndexSubEES", 16, TpP);
				SvcUIntPkg(Cnt, ObP);
				SvcUIntPkg(Bytes, SzP);
				SvcBoolPkg(IsCore, SyP);
				Element ObP2;
				SvcUIntPkg(Cnt, ObP2);
				std::vector<Element*> PV;
				for (auto& E : PStore) PV.push_back(&E);
				SvcArrPkg(PV, PaP);
				SvcObjPkg({ {"si",&SiP},{"name",&NmP},{"type",&TpP},
					{"count",&ObP},{"objects",&ObP2},{"totalSize",&SzP},
					{"system",&SyP},{"params",&PaP} }, Entry);
				Store.push_back(Entry);
				ReleaseOrderDeep(SiP);
				ReleaseOrderDeep(NmP);
				ReleaseOrderDeep(TpP);
				ReleaseOrderDeep(ObP);
				ReleaseOrderDeep(ObP2);
				ReleaseOrderDeep(SzP);
				ReleaseOrderDeep(SyP);
				ReleaseOrderDeep(PaP);
				for (auto& E : PStore) ReleaseOrderDeep(E);
			}
		}

		std::vector<Element*> Items;
		for (auto& E : Store) Items.push_back(&E);
		SvcArrPkg(Items, Range);
		for (auto& E : Store) ReleaseOrderDeep(E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {KRSPDZ 元素}：扫描引擎的问答流图，输出
	// {nodes:[{id,label,state}], edges:[{from,to}], counts:[{state,count}]}。
	// 坏节点触碰体检：逐字段读内层元素 KeySpace 首/尾字节——
	// 浅拷贝/释放竞态留下的"描述符完好但 KeySpace 野"坏节点在
	// 此 AV 并返回 false，外层跳过而非崩溃。薄 __try 壳（无对象
	// 展开，避 C2712）。
	__declspec(noinline) static bool InspectQFlowNodeTouch(Element& Node)
	{
		__try {
			using namespace QuestionNode_Struct;
			unsigned int FCount = GetEleOrderSize(Node);
			if (FCount > 16) { FCount = 16; }
			for (unsigned int F = 0; F < FCount; F++) {
				Element& Sub = GetEleOrder(Node, F);
				if (Sub.KeySpace == nullptr || Sub.Size == 0) { continue; }
				volatile char T0 = Sub.KeySpace[0];
				volatile char T1 = Sub.KeySpace[Sub.Size - 1];
				(void)T0; (void)T1;
				// 仅前驱序（AntecedentQuestionOrder）与后继序（PostQuestionOrder）是 ElementOrder；
				// MapInformation 等裸字节流在长度为 16*k（如 15 字符+"\\0"=16B 的 DemoSolveVerify/CalcResultError）时
				// 绝不可按 Element* 数组解引用，否则 ASCII 字节会被当成野指针触发 AV 并误判存活节点已回收（done）。
				if ((F == AntecedentQuestionOrder || F == PostQuestionOrder) &&
					Sub.Size >= sizeof(Element) &&
					Sub.Size % sizeof(Element) == 0) {
					unsigned int SCount = GetEleOrderSize(Sub);
					if (SCount > 64) { SCount = 64; }
					for (unsigned int S = 0; S < SCount; S++) {
						Element& SSub = GetEleOrder(Sub, S);
						if (SSub.KeySpace == nullptr || SSub.Size == 0) { continue; }
						volatile char U0 = SSub.KeySpace[0];
						volatile char U1 = SSub.KeySpace[SSub.Size - 1];
						(void)U0; (void)U1;
					}
				}
			}
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	bool ServiceInspectQFlowFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element& Engine = GetEleOrder(Domain, 0);
		// 可选作用域过滤：Domain[1] = UInt 地址序（系统调试只看本次任务链）。
		// 缺省（无该槽/空序）时输出全图，inspect 等旧调用行为不变。
		std::set<unsigned int> ScopeAddrs;
		bool ScopeOn = false;
		if (GetEleOrderSize(Domain) > 1 && ElementOrderSetTest(GetEleOrder(Domain, 1), ElementOrderSet)) {
			Element& SO = GetEleOrder(Domain, 1);
			// Domain[1] ���ڼ�������ģʽ������ = �ռ����޸��ٶ���ʱ����ʾ�κνڵ㣩��
			// ��ȱʡ���޸òۣ�ʱ����ȫͼ��inspect �Ⱦɵ�����Ϊ���䡣
			for (unsigned int si = 0; si < GetEleOrderSize(SO); si++) {
				Element& SE = GetEleOrder(SO, si);
				if (SE.KeySpace != nullptr && SE.Size == sizeof(unsigned int)) {
					ScopeAddrs.insert(GetUIntElement(SE));
				}
			}
			// 只有收到至少一个有效 UInt 时才启用 scope。
			// 此前只要有下标 1 且它的形状能过
			// ElementOrderSetTest 就置 ScopeOn=true，于是一个
			// 「2 槽但第 1 槽为空」的调用方（引擎装配期的
			// FakeEng 包装就是这种）会得到 ScopeOn=true + 空地址集，
			// 「不在 scope 内」对每个节点都成立，整张图被过滤成 nodes=[]。
			// 实测：RecursionMap 有 10 个节点，快照却恒为空。
			ScopeOn = !ScopeAddrs.empty();
		}
		auto InScope = [&](unsigned int Addr) -> bool {
			return !ScopeOn || ScopeAddrs.count(Addr) != 0;
		};
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (GetEleOrderSize(Engine) <= KRSPDZ_QuestionMap) {
			SvcEmptyPkg(Range);
			return true;
		}
		Element& QFM = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		if (!ElementOrderSetTest(QFM, ElementOrderSet) ||
			GetEleOrderSize(QFM) <= QFM_Parameter) {
			SvcEmptyPkg(Range);
			return true;
		}
		Element& Prm = GetEleOrder(QFM, QFM_Parameter);
		if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
			GetEleOrderSize(Prm) <= QFM_End) {
			SvcEmptyPkg(Range);
			return true;
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
		Element& Order = GetEleOrder(QFM, QFM_Order);
		unsigned int PageCount = GetEleOrderSize(Order);
		if (PageSize == 0 || !ElementOrderSetTest(Order, ElementOrderSet)) {
			SvcEmptyPkg(Range);
			return true;
		}

		static const char* StateName[8] = {
			"zero", "processed", "tractable", "pending",
			"untractable", "wait", "success", "tra-untractable" };
		static const char* StateText[8] = {
			"\xe9\x9b\xb6\xe6\x80\x81", "\xe5\xb7\xb2\xe5\xa4\x84\xe7\x90\x86", "\xe5\x8f\xaf\xe6\x89\xa7\xe8\xa1\x8c", "\xe6\x8c\x82\xe8\xb5\xb7",
			"\xe4\xb8\x8d\xe5\x8f\xaf\xe6\x89\xa7\xe8\xa1\x8c", "\xe7\xad\x89\xe5\xbe\x85\xe4\xb8\xad", "\xe6\x88\x90\xe5\x8a\x9f", "\xe5\xbe\x85\xe5\x89\x8d\xe9\xa9\xb1" };
		unsigned int StateCnt[8] = { 0 };
		std::vector<Element> NStore, EStore;
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);

		for (unsigned int A = 0; A < End; A++) {
			unsigned int PI = A / PageSize;
			if (PI >= PageCount) break;
			Element& Page = GetEleOrder(Order, PI);
			unsigned int Slot = A % PageSize;
			if (!ElementOrderSetTest(Page, ElementOrderSet) || Slot >= GetEleOrderSize(Page)) break;
			Element& Node = GetEleOrder(Page, Slot);
			if (NullElementSetTest(Node, NullElementSet) ||
				!ElementOrderSetTest(Node, ElementOrderSet) ||
				GetEleOrderSize(Node) <= SuperIndex) {
				continue;
			}
			// 坏节点体检：内层 KeySpace 野的节点整点跳过。
			if (!InspectQFlowNodeTouch(Node)) {
				continue;
			}
			if (!InScope(A)) continue;
			unsigned int State = 0;
			Element& StateEle = GetEleOrder(Node, MapActiveState);
			if (StateEle.KeySpace != nullptr && StateEle.Size == sizeof(unsigned int)) {
				State = GetUIntElement(StateEle) & 0x7;
			}
			StateCnt[State]++;

			// 节点标签：MapInformation 名字流（脚本 Map 名，如 ServiceLoop/
			// ServicePing）优先——PostInspireQuestion 以名字流写入该槽；
			// 其次 SuperIndex → "SI xxxx"；均无则用地址。
			std::string Label;
			Element& MiEle = GetEleOrder(Node, QuestionNode_Struct::MapInformation);
			if (MiEle.KeySpace != nullptr && MiEle.Size > 0) {
				Label.assign(MiEle.KeySpace, MiEle.Size);
				while (!Label.empty() &&
					(Label.back() == '\0' || Label.back() == '\n' ||
					 Label.back() == '\r' || Label.back() == ' ')) {
					Label.pop_back();
				}
			}
			Element& SiEle = GetEleOrder(Node, QuestionNode_Struct::SuperIndex);
			if (Label.empty() && SuperIndexSetTest(SiEle, SuperIndexSet)) {
				SuperIndexToUIntFunction(SiEle, UIntE);
				Label = "SI " + std::to_string(GetUIntElement(UIntE));
			}
			if (Label.empty()) {
				Label = "node #" + std::to_string(A);
			}
			std::string Id = "n" + std::to_string(A);
			Element IdP, LbP, StP, StxP, AdP, N, AnteArr;
			SvcStrPkgN(Id, IdP);
			SvcStrPkgN(GbkToUtf8(Label.data(), (unsigned int)Label.size()), LbP);
			SvcStrPkg(StateName[State], (unsigned int)strlen(StateName[State]), StP);
			SvcStrPkgN(StateText[State], StxP);
			SvcUIntPkg(A, AdP);
			{
				std::vector<Element> AnteVec;
				std::vector<Element*> AV;
				Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
				if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
					unsigned int ASize = GetEleOrderSize(AnteOrd);
					for (unsigned int midA = 0; midA + 1 < ASize; midA += 2) {
						Element& Tgt = GetEleOrder(AnteOrd, midA);
						if (Tgt.KeySpace == nullptr || Tgt.Size != sizeof(unsigned int)) {
							continue;
						}
						if (!InScope(GetUIntElement(Tgt))) continue;
						Element AUInt;
						SvcUIntPkg(GetUIntElement(Tgt), AUInt);
						AnteVec.push_back(AUInt);
					}
				}
				for (auto& E2 : AnteVec) AV.push_back(&E2);
				SvcArrPkg(AV, AnteArr);
			}
			SvcObjPkg({ {"id",&IdP},{"label",&LbP},{"state",&StP},
				{"stateText",&StxP},{"addr",&AdP},{"ante",&AnteArr} }, N);
			NStore.push_back(N);
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, LbP);
			ReleaseElementFunction(EmptyElement, StP);
			ReleaseElementFunction(EmptyElement, StxP);
			ReleaseElementFunction(EmptyElement, AdP);
			ReleaseElementFunction(EmptyElement, AnteArr);

			// 图拓扑边：PostQuestionOrder 序偶 {后继地址, 端口索引} —— 正规
			// 问答流图边（NextAddress 是状态链表指针，非图边——此前误作
			// 边渲染，致执行中节点与首个待前驱节点间断裂呈并行假象）。
			Element& PostOrd = GetEleOrder(Node, PostQuestionOrder);
			if (ElementOrderSetTest(PostOrd, ElementOrderSet)) {
				unsigned int OSize = GetEleOrderSize(PostOrd);
				for (unsigned int midO = 0; midO + 1 < OSize; midO += 2) {
					Element& Tgt = GetEleOrder(PostOrd, midO);
					if (Tgt.KeySpace == nullptr || Tgt.Size != sizeof(unsigned int)) {
						continue;
					}
					unsigned int TgtAddr = GetUIntElement(Tgt);
					if (TgtAddr == UINT_MAX || TgtAddr >= End) {
						continue;
					}
					if (!InScope(TgtAddr)) continue;
					Element FP, TP, E;
					SvcStrPkgN(Id, FP);
					SvcStrPkgN("n" + std::to_string(TgtAddr), TP);
					SvcObjPkg({ {"from",&FP},{"to",&TP} }, E);
					EStore.push_back(E);
					ReleaseElementFunction(EmptyElement, FP);
					ReleaseElementFunction(EmptyElement, TP);
				}
			}
		}

		Element NodesArr, EdgesArr, CntArr;
		{
			std::vector<Element*> NV;
			for (auto& E : NStore) NV.push_back(&E);
			SvcArrPkg(NV, NodesArr);
		}
		{
			std::vector<Element*> EV;
			for (auto& E : EStore) EV.push_back(&E);
			SvcArrPkg(EV, EdgesArr);
		}
		{
			std::vector<Element> CStore(8);
			std::vector<Element*> CV;
			for (int I = 0; I < 8; I++) {
				Element SP, SXP, CP;
				SvcStrPkg(StateName[I], (unsigned int)strlen(StateName[I]), SP);
				SvcStrPkgN(StateText[I], SXP);
				SvcUIntPkg(StateCnt[I], CP);
				SvcObjPkg({ {"state",&SP},{"stateText",&SXP},{"count",&CP} }, CStore[I]);
				ReleaseElementFunction(EmptyElement, SP);
				ReleaseElementFunction(EmptyElement, SXP);
				ReleaseElementFunction(EmptyElement, CP);
				CV.push_back(&CStore[I]);
			}
			SvcArrPkg(CV, CntArr);
			for (auto& E : CStore) ReleaseElementFunction(EmptyElement, E);
		}
		Element SrcP;
		SvcStrPkgN("Service KRSPDZ engine", SrcP);
		SvcObjPkg({ {"source",&SrcP},{"nodes",&NodesArr},{"edges",&EdgesArr},
			{"counts",&CntArr} }, Range);
		ReleaseElementFunction(EmptyElement, SrcP);
		ReleaseElementFunction(EmptyElement, NodesArr);
		ReleaseElementFunction(EmptyElement, EdgesArr);
		ReleaseElementFunction(EmptyElement, CntArr);
		for (auto& E : NStore) ReleaseElementFunction(EmptyElement, E);
		for (auto& E : EStore) ReleaseElementFunction(EmptyElement, E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// ServiceInspectQFlowFunction 的 SEH 壳。
	//
	// 它按 End 遍历整张 QuestionFlowMap，逐节点取标签/状态/后继，
	// 中间任何一层为空都会解引用 nullptr+偏移。函数体内没有
	// __try，而访问违例不是 C++ 异常，catch(...) 接不到——表现是
	// Range 只被填了一部分（实测 snapn=2，正常应是 4 项），上层
	// 看到 flow.nodes=[] 却不知道是这里中途崩了。
	__declspec(noinline) bool ServiceInspectQFlowGuardedFunction(Element& Domain, Element& Range)
	{
		__try {
			return ServiceInspectQFlowFunction(Domain, Range);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			fprintf(stderr, "[QFLOWse] av code=0x%08X%c", (unsigned int)GetExceptionCode(), 10);
			fflush(stderr);
			ZeroElementFunction(EmptyElement, Range);
			return false;
		}
	}

	// ===== 系统调试链式流图：按"任务链"出图而非整图过滤 =====
	// Domain = {Engine视图(order{QFM}), KeysOrd, BuildsOrd}
	//   KeysOrd   = order{键名流}（已登记的投递任务键）
	//   BuildsOrd = order{ 行{键名流, Start UInt, End UInt} }（BK 构建记录）
	// 语义（对齐脚本调试）：每条被捕获构建的任务链独立成图；
	//   未捕获的挂起占位节点单节点成链（state="pending"）；
	//   无存活节点的链（已执行完回收）从渲染中剔除；
	//   槽位复用时地址归属最后覆盖它的构建。
	// Range = {source, chains:[{key,state,nodes,edges}], nodes, edges, counts}
	bool ServiceSandboxChainFlowFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		struct SnapN {
			unsigned int Addr = 0;
			std::string MI;
			std::vector<unsigned int> Ante;
			unsigned int Flags = 0;
			bool Replaced = false;
		};
		struct ChainBuild {
			std::string Key; unsigned int Start = 0, End = 0;
			unsigned int ReplaceAddr = UINT_MAX;
			std::set<unsigned int> Live;
			std::vector<SnapN> Snaps;
			unsigned int PostAddr = 0; bool HasPost = false;
			// 父任务键：由投递者归属（Poster 所在链）解析。catalog 的
			// parent 字段与 chains 之间的父→子边都必须由它派生——否则
			// 调试图上每条链都是无父孤岛，看不出「谁指向这个父任务」。
			std::string ParentKey;
		};
		struct PostR {
			std::string Key; unsigned int Addr = 0;
			unsigned int Tick = 0; bool Used = false;
			unsigned int Poster = 0;
		};
		std::set<std::string> TrackKeys;
		std::vector<ChainBuild> Builds;
		std::vector<PostR> Posts;
		try {
			if (GetEleOrderSize(Domain) > 1 &&
				ElementOrderSetTest(GetEleOrder(Domain, 1), ElementOrderSet)) {
				Element& KO = GetEleOrder(Domain, 1);
				for (unsigned int si = 0; si < GetEleOrderSize(KO); si++) {
					Element& K = GetEleOrder(KO, si);
					if (K.KeySpace == nullptr || K.Size == 0) continue;
					std::string Ks(K.KeySpace, K.Size);
					while (!Ks.empty() && Ks.back() == '\0') Ks.pop_back();
					if (!Ks.empty()) TrackKeys.insert(Ks);
				}
			}
			if (GetEleOrderSize(Domain) > 2 &&
				ElementOrderSetTest(GetEleOrder(Domain, 2), ElementOrderSet)) {
				Element& BO = GetEleOrder(Domain, 2);
				for (unsigned int bi = 0; bi < GetEleOrderSize(BO); bi++) {
					Element& Row = GetEleOrder(BO, bi);
					if (!ElementOrderSetTest(Row, ElementOrderSet) ||
						GetEleOrderSize(Row) < 3) continue;
					ChainBuild B;
					Element& K = GetEleOrder(Row, 0);
					if (K.KeySpace != nullptr && K.Size > 0) {
						B.Key.assign(K.KeySpace, K.Size);
						while (!B.Key.empty() && B.Key.back() == '\0') B.Key.pop_back();
					}
					if (GetEleOrder(Row, 1).KeySpace != nullptr) B.Start = GetUIntElement(GetEleOrder(Row, 1));
					if (GetEleOrder(Row, 2).KeySpace != nullptr) B.End = GetUIntElement(GetEleOrder(Row, 2));
					// row[3] = build-time graph skeleton {addr,mi,anteOrd}xK
					if (GetEleOrderSize(Row) > 3 &&
						ElementOrderSetTest(GetEleOrder(Row, 3), ElementOrderSet)) {
						Element& NO = GetEleOrder(Row, 3);
						for (unsigned int ni = 0; ni < GetEleOrderSize(NO); ni++) {
							Element& NR = GetEleOrder(NO, ni);
							if (!ElementOrderSetTest(NR, ElementOrderSet) ||
								GetEleOrderSize(NR) < 3) continue;
							SnapN S;
							if (GetEleOrder(NR, 0).KeySpace != nullptr)
								S.Addr = GetUIntElement(GetEleOrder(NR, 0));
							Element& M = GetEleOrder(NR, 1);
							if (M.KeySpace != nullptr && M.Size > 0) {
								S.MI.assign(M.KeySpace, M.Size);
								while (!S.MI.empty() && S.MI.back() == '\0') S.MI.pop_back();
							}
							Element& AO = GetEleOrder(NR, 2);
							if (ElementOrderSetTest(AO, ElementOrderSet)) {
								for (unsigned int ai = 0; ai < GetEleOrderSize(AO); ai++) {
									Element& T = GetEleOrder(AO, ai);
									if (T.KeySpace == nullptr ||
										T.Size != sizeof(unsigned int)) continue;
									S.Ante.push_back(GetUIntElement(T));
								}
							}
							if (GetEleOrderSize(NR) > 3 &&
								GetEleOrder(NR, 3).KeySpace != nullptr) {
								S.Flags = GetUIntElement(GetEleOrder(NR, 3));
							}
							B.Snaps.push_back(S);
						}
					}
					if (GetEleOrderSize(Row) > 4 &&
						GetEleOrder(Row, 4).KeySpace != nullptr &&
						GetEleOrder(Row, 4).Size == sizeof(unsigned int)) {
						B.ReplaceAddr = GetUIntElement(GetEleOrder(Row, 4));
					}
					if (B.Key.empty() || (B.End <= B.Start && B.Snaps.empty())) continue;
					TrackKeys.insert(B.Key);
					Builds.push_back(B);
				}
			}
			// Domain[3] = posted pending parents {key bytes, node addr}xN
			if (GetEleOrderSize(Domain) > 3 &&
				ElementOrderSetTest(GetEleOrder(Domain, 3), ElementOrderSet)) {
				Element& PO = GetEleOrder(Domain, 3);
				for (unsigned int pi = 0; pi < GetEleOrderSize(PO); pi++) {
					Element& Row = GetEleOrder(PO, pi);
					if (!ElementOrderSetTest(Row, ElementOrderSet) ||
						GetEleOrderSize(Row) < 2) continue;
					PostR P;
					Element& K = GetEleOrder(Row, 0);
					if (K.KeySpace != nullptr && K.Size > 0) {
						P.Key.assign(K.KeySpace, K.Size);
						while (!P.Key.empty() && P.Key.back() == 0) P.Key.pop_back();
					}
					if (GetEleOrder(Row, 1).KeySpace != nullptr)
						P.Addr = GetUIntElement(GetEleOrder(Row, 1));
					if (GetEleOrderSize(Row) > 2 &&
						GetEleOrder(Row, 2).KeySpace != nullptr)
						P.Tick = GetUIntElement(GetEleOrder(Row, 2));
					if (GetEleOrderSize(Row) > 3 &&
						GetEleOrder(Row, 3).KeySpace != nullptr)
						P.Poster = GetUIntElement(GetEleOrder(Row, 3));
					if (P.Key.empty() || P.Addr == UINT_MAX) continue;
					TrackKeys.insert(P.Key);
					Posts.push_back(P);
				}
			}
		}
		catch (...) {}

		static int ChfDiag = -1;
		if (ChfDiag < 0) { char* DE = nullptr; size_t DL = 0; _dupenv_s(&DE, &DL, "QA_DIAG"); ChfDiag = (DE != nullptr) ? 1 : 0; free(DE); }
		if (ChfDiag) {
			fprintf(stderr, "[CHF] keys=%u builds=%u posts=%u\n",
				(unsigned int)TrackKeys.size(), (unsigned int)Builds.size(), (unsigned int)Posts.size());
			for (auto& P2 : Posts)
				fprintf(stderr, "[CHF] post key=%s a=%u poster=%u\n", P2.Key.c_str(), P2.Addr, P2.Poster);
			fflush(stderr);
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element& Engine = GetEleOrder(Domain, 0);
		if (GetEleOrderSize(Engine) <= KRSPDZ_QuestionMap) { SvcEmptyPkg(Range); return true; }
		Element& QFM = GetEleOrder(Engine, KRSPDZ_QuestionMap);
		if (!ElementOrderSetTest(QFM, ElementOrderSet) ||
			GetEleOrderSize(QFM) <= QFM_Parameter) { SvcEmptyPkg(Range); return true; }
		Element& Prm = GetEleOrder(QFM, QFM_Parameter);
		if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
			GetEleOrderSize(Prm) <= QFM_End) { SvcEmptyPkg(Range); return true; }
		unsigned int PageSize = GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(Prm, QFM_End));
		Element& Order = GetEleOrder(QFM, QFM_Order);
		unsigned int PageCount = GetEleOrderSize(Order);
		if (PageSize == 0 || !ElementOrderSetTest(Order, ElementOrderSet)) {
			SvcEmptyPkg(Range); return true;
		}

		static const char* StateName[9] = {
			"zero", "processed", "tractable", "pending",
			"untractable", "wait", "success", "tra-untractable", "done" };
		static const char* StateText[9] = {
			"\xe9\x9b\xb6\xe6\x80\x81", "\xe5\xb7\xb2\xe5\xa4\x84\xe7\x90\x86", "\xe5\x8f\xaf\xe6\x89\xa7\xe8\xa1\x8c", "\xe6\x8c\x82\xe8\xb5\xb7",
			"\xe4\xb8\x8d\xe5\x8f\xaf\xe6\x89\xa7\xe8\xa1\x8c", "\xe7\xad\x89\xe5\xbe\x85\xe4\xb8\xad", "\xe6\x88\x90\xe5\x8a\x9f", "\xe5\xbe\x85\xe5\x89\x8d\xe9\xa9\xb1", "\xe5\xb7\xb2\xe5\xae\x8c\xe6\x88\x90" };
		unsigned int StateCnt[9] = { 0 };
		std::vector<Element> MergedN, MergedE, ChainObjs;
		std::set<unsigned int> Claimed;

		auto InfraMI = [](const std::string& MI) -> bool {
			return MI.compare(0, 19, "KRSPollingDrivenZero") == 0 ||
				MI == "DbgCatchKeyedPending" || MI == "ServiceRouteDomain" ||
				MI == "BootstrapBuildKeyedSolution" || MI == "BootstrapInspireRearm" ||
				MI == "BootstrapPostInspireQuestion" || MI == "BootstrapInspireWindDown" ||
				MI == "BootstrapWaitInspireDrain" || MI == "BootstrapCatchInspire" ||
				MI == "DbgInspireLoop";
		};
		auto NodeAt = [&](unsigned int A) -> Element* {
			unsigned int PI = A / PageSize, Slot = A % PageSize;
			if (PI >= PageCount) return nullptr;
			Element& Page = GetEleOrder(Order, PI);
			if (!ElementOrderSetTest(Page, ElementOrderSet) ||
				Slot >= GetEleOrderSize(Page)) return nullptr;
			Element& Node = GetEleOrder(Page, Slot);
			if (NullElementSetTest(Node, NullElementSet) ||
				!ElementOrderSetTest(Node, ElementOrderSet) ||
				GetEleOrderSize(Node) <= SuperIndex) return nullptr;
			if (!InspectQFlowNodeTouch(Node)) return nullptr;
			return &Node;
		};
		auto NodeMI = [&](Element& Node) -> std::string {
			std::string MI;
			Element& M = GetEleOrder(Node, MapInformation);
			if (M.KeySpace != nullptr && M.Size > 0) {
				MI.assign(M.KeySpace, M.Size);
				while (!MI.empty() && MI.back() == '\0') MI.pop_back();
			}
			return MI;
		};
		// 槽位复用归属：地址属于最后一个覆盖它的构建
		auto OwnerOf = [&](unsigned int A) -> int {
			for (int i = (int)Builds.size() - 1; i >= 0; i--) {
				for (auto& S : Builds[i].Snaps) {
					if (S.Addr == A) return i;
				}
				if (A >= Builds[i].Start && A < Builds[i].End) return i;
			}
			return -1;
		};

		// 投递->构建配对：优先按构建时精确被替换的占位地址 ReplaceAddr 匹配，
		// 其次退回同键先到先得（重复投递依序对应各次构建）。
		for (unsigned int bi = 0; bi < Builds.size(); bi++) {
			if (Builds[bi].ReplaceAddr != UINT_MAX) {
				for (auto& P : Posts) {
					if (!P.Used && P.Key == Builds[bi].Key && P.Addr == Builds[bi].ReplaceAddr) {
						Builds[bi].PostAddr = P.Addr; Builds[bi].HasPost = true;
						P.Used = true;
						break;
					}
				}
				if (Builds[bi].HasPost) continue;
			}
			for (auto& P : Posts) {
				if (!P.Used && P.Key == Builds[bi].Key) {
					Builds[bi].PostAddr = P.Addr; Builds[bi].HasPost = true;
					P.Used = true;
					break;
				}
			}
		}


		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);

		// 节点 → {id,label,state,stateText,addr,ante}；ante 仅保留 InSet 内前驱
		auto PackNode = [&](unsigned int A, Element& Node,
			const std::set<unsigned int>& InSet, const std::string& Pfx,
			Element& Out) -> unsigned int {
			unsigned int State = 0, Raw = 0;
			Element& SE = GetEleOrder(Node, MapActiveState);
			if (SE.KeySpace != nullptr && SE.Size == sizeof(unsigned int)) {
				Raw = GetUIntElement(SE);
				State = Raw & 0x7;
			}
			StateCnt[State]++;
			std::string Label = NodeMI(Node);
			Element& SiE = GetEleOrder(Node, SuperIndex);
			if (Label.empty() && SuperIndexSetTest(SiE, SuperIndexSet)) {
				SuperIndexToUIntFunction(SiE, UIntE);
				Label = "SI " + std::to_string(GetUIntElement(UIntE));
			}
			if (Label.empty()) Label = "node #" + std::to_string(A);
			std::string Id = Pfx + "n" + std::to_string(A);
			Element IdP, LbP, StP, StxP, AdP, N, AnteArr, InP, AnteRaw;
			std::vector<Element> ARaw;
			std::vector<Element*> ARV;
			SvcStrPkgN(Id, IdP);
			SvcStrPkgN(GbkToUtf8(Label.data(), (unsigned int)Label.size()), LbP);
			SvcStrPkg(StateName[State], (unsigned int)strlen(StateName[State]), StP);
			SvcStrPkgN(StateText[State], StxP);
			SvcUIntPkg(A, AdP);
			{
				std::vector<Element> AStore;
				std::vector<Element*> AV;
				Element& AnteOrd = GetEleOrder(Node, AntecedentQuestionOrder);
				if (ElementOrderSetTest(AnteOrd, ElementOrderSet)) {
					unsigned int ASize = GetEleOrderSize(AnteOrd);
					for (unsigned int mA = 0; mA + 1 < ASize; mA += 2) {
						Element& T = GetEleOrder(AnteOrd, mA);
						if (T.KeySpace == nullptr || T.Size != sizeof(unsigned int)) continue;
						{
							Element AR;
							SvcUIntPkg(GetUIntElement(T), AR);
							ARaw.push_back(AR);
						}
						if (!InSet.count(GetUIntElement(T))) continue;
						Element AU;
						SvcUIntPkg(GetUIntElement(T), AU);
						AStore.push_back(AU);
					}
				}
				for (auto& E2 : AStore) AV.push_back(&E2);
				SvcArrPkg(AV, AnteArr);
				for (auto& E3 : ARaw) ARV.push_back(&E3);
				SvcArrPkg(ARV, AnteRaw);
			}
			SvcUIntPkg((Raw & 0x100) ? 1u : 0u, InP);
			SvcObjPkg({ {"id",&IdP},{"label",&LbP},{"state",&StP},
				{"stateText",&StxP},{"addr",&AdP},{"ante",&AnteArr},
				{"anteAll",&AnteRaw},
				{"inspire",&InP} }, N);
			Out &= N;
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, LbP);
			ReleaseElementFunction(EmptyElement, StP);
			ReleaseElementFunction(EmptyElement, StxP);
			ReleaseElementFunction(EmptyElement, AdP);
			ReleaseElementFunction(EmptyElement, AnteArr);
			ReleaseElementFunction(EmptyElement, AnteRaw);
			for (auto& E3 : ARaw) ReleaseElementFunction(EmptyElement, E3);
			ReleaseElementFunction(EmptyElement, InP);
			return Raw;
		};

		// Done skeleton node: recycled snapshot node. Flags carries the
		// build-time MapActiveState (inspire bit 0x100) so expanded
		// inspire placeholders keep their dedicated rendering.
		auto PackDone = [&](unsigned int A, const std::string& Label,
			const std::vector<unsigned int>& AnteIn, unsigned int Flags,
			const std::string& Pfx, Element& Out) -> unsigned int {
			StateCnt[8]++;
			std::string Lb = Label.empty() ? ("node #" + std::to_string(A)) : Label;
			Element IdP, LbP, StP, StxP, AdP, N, AnteArr, InP;
			SvcStrPkgN(Pfx + "n" + std::to_string(A), IdP);
			SvcStrPkgN(GbkToUtf8(Lb.data(), (unsigned int)Lb.size()), LbP);
			SvcStrPkg("done", 4, StP);
			SvcStrPkgN(StateText[8], StxP);
			SvcUIntPkg(A, AdP);
			{
				std::vector<Element> AStore;
				std::vector<Element*> AV;
				for (auto a2 : AnteIn) {
					Element AU;
					SvcUIntPkg(a2, AU);
					AStore.push_back(AU);
				}
				for (auto& E2 : AStore) AV.push_back(&E2);
				SvcArrPkg(AV, AnteArr);
			}
			SvcUIntPkg((Flags & 0x100) ? 1u : 0u, InP);
			SvcObjPkg({ {"id",&IdP},{"label",&LbP},{"state",&StP},
				{"stateText",&StxP},{"addr",&AdP},{"ante",&AnteArr},
				{"inspire",&InP} }, N);
			Out &= N;
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, LbP);
			ReleaseElementFunction(EmptyElement, StP);
			ReleaseElementFunction(EmptyElement, StxP);
			ReleaseElementFunction(EmptyElement, AdP);
			ReleaseElementFunction(EmptyElement, AnteArr);
			ReleaseElementFunction(EmptyElement, InP);
			return Flags;
		};

		
// 每链：构建时骨架出全图（存活=实时态，回收=done），无快照回退区间扫描；
		// 链无存活节点即剔除。
		for (unsigned int bi = 0; bi < Builds.size(); bi++) {
			ChainBuild& B = Builds[bi];
			std::string Pfx = "c" + std::to_string(bi) + "_";
			std::vector<Element> Ns, Es;
			unsigned int LiveCnt = 0;
			bool HasInspire = false;
			if (!B.Snaps.empty()) {
				std::set<unsigned int> SnapSet;
				for (auto& S : B.Snaps) SnapSet.insert(S.Addr);
				// 投递的 Pending 父节点作链头：仍存活=实时 pending，
				// 已被捕获替换（物理移除/槽位复用）=done——直观呈现
				// "投递 -> 被解决方案图替换"的过程。
				if (B.HasPost) {
					Claimed.insert(B.PostAddr);
					Element* PP = NodeAt(B.PostAddr);
					bool PLive = PP != nullptr && NodeMI(*PP) == B.Key;
					Element PPk;
					if (PLive) {
						LiveCnt++;
						if (PackNode(B.PostAddr, *PP, SnapSet, Pfx, PPk) & 0x100) {
							HasInspire = true;
						}
					}
					else {
						if (PackDone(B.PostAddr, B.Key,
							std::vector<unsigned int>(), 0x103u, Pfx, PPk) & 0x100) {
							HasInspire = true;
						}
					}
					Ns.push_back(PPk);
				}
				for (auto& S : B.Snaps) {
					Element* NP = NodeAt(S.Addr);
					bool Live = NP != nullptr && OwnerOf(S.Addr) == (int)bi &&
						NodeMI(*NP) == S.MI;
					std::vector<unsigned int> An;
					for (auto a2 : S.Ante) {
						if (SnapSet.count(a2)) An.push_back(a2);
					}
					Element NPk;
					if (Live) {
						LiveCnt++;
						Claimed.insert(S.Addr);
						if (PackNode(S.Addr, *NP, SnapSet, Pfx, NPk) & 0x100) {
							HasInspire = true;
						}
					}
					else {
						if (PackDone(S.Addr, S.MI, An, S.Flags, Pfx, NPk) & 0x100) {
							HasInspire = true;
						}
					}
					Ns.push_back(NPk);
					for (auto a2 : An) {
						Element FP, TP, E;
						SvcStrPkgN(Pfx + "n" + std::to_string(a2), FP);
						SvcStrPkgN(Pfx + "n" + std::to_string(S.Addr), TP);
						SvcObjPkg({ {"from",&FP},{"to",&TP} }, E);
						Es.push_back(E);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, TP);
					}
					// 图入口（骨架内无前驱的节点）从投递父节点接入，
					// 表示"该父任务被此问答流图替换"。
					if (B.PostAddr != 0 && An.empty()) {
						Element FP, TP, E;
						SvcStrPkgN(Pfx + "n" + std::to_string(B.PostAddr), FP);
						SvcStrPkgN(Pfx + "n" + std::to_string(S.Addr), TP);
						SvcObjPkg({ {"from",&FP},{"to",&TP} }, E);
						Es.push_back(E);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, TP);
					}
				}
			}
			else {
				for (unsigned int A = B.Start; A < B.End; A++) {
					if (OwnerOf(A) != (int)bi) continue;
					Element* NP = NodeAt(A);
					if (NP == nullptr) continue;
					if (InfraMI(NodeMI(*NP))) continue;
					B.Live.insert(A);
					Claimed.insert(A);
				}
				LiveCnt = (unsigned int)B.Live.size();
				for (auto A : B.Live) {
					Element* NP = NodeAt(A);
					if (NP == nullptr) continue;
					Element NPk;
					if (PackNode(A, *NP, B.Live, Pfx, NPk) & 0x100) {
						HasInspire = true;
					}
					Ns.push_back(NPk);
					Element& PostOrd = GetEleOrder(*NP, PostQuestionOrder);
					if (ElementOrderSetTest(PostOrd, ElementOrderSet)) {
						unsigned int OSize = GetEleOrderSize(PostOrd);
						for (unsigned int mO = 0; mO + 1 < OSize; mO += 2) {
							Element& T = GetEleOrder(PostOrd, mO);
							if (T.KeySpace == nullptr || T.Size != sizeof(unsigned int)) continue;
							unsigned int TA = GetUIntElement(T);
							if (!B.Live.count(TA)) continue;
							Element FP, TP, E;
							SvcStrPkgN(Pfx + "n" + std::to_string(A), FP);
							SvcStrPkgN(Pfx + "n" + std::to_string(TA), TP);
							SvcObjPkg({ {"from",&FP},{"to",&TP} }, E);
							Es.push_back(E);
							ReleaseElementFunction(EmptyElement, FP);
							ReleaseElementFunction(EmptyElement, TP);
						}
					}
				}
			}
			// Finished / fully-replaced chains stay rendered (state=done):
			// a completed solution keeps its skeleton band instead of
			// disappearing from the render area.
			if (Ns.empty()) {
				Element NPk;
				PackDone(0xFF000000u + bi, B.Key,
					std::vector<unsigned int>(), 0, Pfx, NPk);
				Ns.push_back(NPk);
			}
			const char* CState = LiveCnt ?
				(HasInspire ? "waiting" : "running") : "done";
			Element KP, SP, NArr, EArr, CO;
			SvcStrPkgN(GbkToUtf8(B.Key.data(), (unsigned int)B.Key.size()), KP);
			SvcStrPkg(CState, (unsigned int)strlen(CState), SP);
			{
				std::vector<Element*> NV;
				for (auto& E : Ns) NV.push_back(&E);
				SvcArrPkg(NV, NArr);
				std::vector<Element*> EV;
				for (auto& E : Es) EV.push_back(&E);
				SvcArrPkg(EV, EArr);
			}
			SvcObjPkg({ {"key",&KP},{"state",&SP},{"nodes",&NArr},{"edges",&EArr} }, CO);
			ChainObjs.push_back(CO);
			for (auto& E : Ns) MergedN.push_back(E);
			for (auto& E : Es) MergedE.push_back(E);
			ReleaseElementFunction(EmptyElement, KP);
			ReleaseElementFunction(EmptyElement, SP);
			ReleaseElementFunction(EmptyElement, NArr);
			ReleaseElementFunction(EmptyElement, EArr);
		}

		// 已投递未捕获的 Pending 父节点：按投递记录出单节点 pending 链
		for (unsigned int pi2 = 0; pi2 < Posts.size(); pi2++) {
			PostR& P = Posts[pi2];
			std::string Pfx = "p" + std::to_string(pi2) + "_";
			if (P.Used || Claimed.count(P.Addr)) continue;
			if (InfraMI(P.Key)) continue;
			Element* PP = NodeAt(P.Addr);
			bool Alive = PP != nullptr && NodeMI(*PP) == P.Key;
			// Replaced-but-unbuilt posts keep a done placeholder
			// instead of expiring - the chain stays visible.
			std::set<unsigned int> Solo;
			Solo.insert(P.Addr);
			Element NPk;
			if (Alive) PackNode(P.Addr, *PP, Solo, Pfx, NPk);
			else PackDone(P.Addr, P.Key,
				std::vector<unsigned int>(), 0x103u, Pfx, NPk);
			Element KP, SP, NArr, EArr, CO;
			SvcStrPkgN(GbkToUtf8(P.Key.data(), (unsigned int)P.Key.size()), KP);
			SvcStrPkg("pending", 7, SP);
			{
				std::vector<Element*> NV;
				NV.push_back(&NPk);
				SvcArrPkg(NV, NArr);
				std::vector<Element*> EV;
				SvcArrPkg(EV, EArr);
			}
			SvcObjPkg({ {"key",&KP},{"state",&SP},{"nodes",&NArr},{"edges",&EArr} }, CO);
			ChainObjs.push_back(CO);
			MergedN.push_back(NPk);
			Claimed.insert(P.Addr);
			ReleaseElementFunction(EmptyElement, KP);
			ReleaseElementFunction(EmptyElement, SP);
			ReleaseElementFunction(EmptyElement, NArr);
			ReleaseElementFunction(EmptyElement, EArr);
		}

		// 未捕获的投递/启发挂起占位：单节点 pending 链
		for (unsigned int A = 0; A < End; A++) {
			if (Claimed.count(A) || OwnerOf(A) >= 0) continue;
			Element* NP = NodeAt(A);
			if (NP == nullptr) continue;
			Element& SE = GetEleOrder(*NP, MapActiveState);
			unsigned int St = (SE.KeySpace != nullptr && SE.Size == sizeof(unsigned int)) ?
				(GetUIntElement(SE) & 0x7) : 0;
			if (St != 3) continue;
			std::string MI = NodeMI(*NP);
			if (MI.empty() || !TrackKeys.count(MI)) continue;
			std::set<unsigned int> Solo;
			Solo.insert(A);
			Element NPk;
			std::string Pfx = "u_";
			PackNode(A, *NP, Solo, Pfx, NPk);
			Element KP, SP, NArr, EArr, CO;
			SvcStrPkgN(GbkToUtf8(MI.data(), (unsigned int)MI.size()), KP);
			SvcStrPkg("pending", 7, SP);
			{
				std::vector<Element*> NV;
				NV.push_back(&NPk);
				SvcArrPkg(NV, NArr);
				std::vector<Element*> EV;
				SvcArrPkg(EV, EArr);
			}
			SvcObjPkg({ {"key",&KP},{"state",&SP},{"nodes",&NArr},{"edges",&EArr} }, CO);
			ChainObjs.push_back(CO);
			MergedN.push_back(NPk);
			Claimed.insert(A);
			ReleaseElementFunction(EmptyElement, KP);
			ReleaseElementFunction(EmptyElement, SP);
			ReleaseElementFunction(EmptyElement, NArr);
			ReleaseElementFunction(EmptyElement, EArr);
		}

		if (ChfDiag) { fprintf(stderr, "[CHF] chains=%u mergedN=%u\n", (unsigned int)ChainObjs.size(), (unsigned int)MergedN.size()); fflush(stderr); }
				// Cross-chain replace links: an inspire placeholder inside a parent
		// skeleton (Flags&0x100, MI=child key) is expanded in place into the
		// child solution - draw a dashed link parent-node -> child entry so
		// the substitution point stays visible after both graphs finish.
		std::vector<Element> LinkEs;
		if (ChfDiag) {
			for (unsigned int dj = 0; dj < Builds.size(); dj++) {
				unsigned int InC = 0;
				for (auto& S2 : Builds[dj].Snaps) {
					if (S2.Flags & 0x100) InC++;
					fprintf(stderr, "[CHF] b%u snap a=%u f=0x%x mi=%s\n",
						dj, S2.Addr, S2.Flags, S2.MI.c_str());
				}
				fprintf(stderr, "[CHF] b%u key=%s post=%u snaps=%u insp=%u\n",
					dj, Builds[dj].Key.c_str(), Builds[dj].PostAddr,
					(unsigned int)Builds[dj].Snaps.size(), InC);
			}
			fflush(stderr);
		}
		for (unsigned int cj = 0; cj < Builds.size(); cj++) {
			ChainBuild& C = Builds[cj];
			unsigned int To = C.PostAddr;
			bool ToFound = C.HasPost;
			if (!ToFound) {
				std::set<unsigned int> CS;
				for (auto& S : C.Snaps) CS.insert(S.Addr);
				for (auto& S : C.Snaps) {
					bool HasIn = false;
					for (auto a3 : S.Ante) {
						if (CS.count(a3)) { HasIn = true; break; }
					}
					if (!HasIn) { To = S.Addr; ToFound = true; break; }
				}
			}
			if (!ToFound) continue;
			std::string CPfx = "c" + std::to_string(cj) + "_";
			// Poster attribution (current model): the posting work node
			// (CalcPostKeyedTask) stamps its own addr into the post record
			// at execute time; OwnerOf resolves it to the parent chain.
			unsigned int PosterA = 0;
			for (auto& P : Posts) { if (C.HasPost && P.Key == C.Key && P.Addr == C.PostAddr) { PosterA = P.Poster; break; } }
			if (PosterA != 0 && PosterA != UINT_MAX) {
				int Pj2 = -1;
				unsigned int FromA = PosterA;
				std::string FromMI;
				auto IsPostMapMI = [](const std::string& M) -> bool {
					return M == "CalcPostKeyedTask" || M == "CalcPostKeyedIf" ||
						M == "BootstrapPostIf" || M == "BootstrapPostInspireQuestion";
				};
				// 仅在 cj 之前已构建的父链中逆序解析 PosterA，避免后续子链复用该 QFM 槽位后反向篡改父链归属。
				for (int pi3 = (int)cj - 1; pi3 >= 0 && Pj2 < 0; pi3--) {
					for (auto& S3 : Builds[pi3].Snaps) {
						if (S3.Addr == PosterA && IsPostMapMI(S3.MI)) {
							Pj2 = pi3; FromA = S3.Addr; FromMI = S3.MI; break;
						}
					}
				}
				for (int pi3 = (int)cj - 1; pi3 >= 0 && Pj2 < 0; pi3--) {
					for (auto& S3 : Builds[pi3].Snaps) {
						if (S3.Addr == PosterA) {
							Pj2 = pi3; FromA = S3.Addr; FromMI = S3.MI; break;
						}
					}
				}
				for (int pi3 = (int)cj - 1; pi3 >= 0 && Pj2 < 0; pi3--) {
					for (auto& S3 : Builds[pi3].Snaps) {
						if (IsPostMapMI(S3.MI)) {
							Pj2 = pi3; FromA = S3.Addr; FromMI = S3.MI; break;
						}
					}
				}
				for (int pi3 = (int)cj - 1; pi3 >= 0 && Pj2 < 0; pi3--) {
					if (PosterA >= Builds[pi3].Start && PosterA < Builds[pi3].End) {
						Pj2 = pi3; break;
					}
				}
				if (Pj2 >= 0 && Pj2 < (int)cj) {
					Element FP, TP, KP2, SJ, E;
					std::string PPfx2 = "c" + std::to_string(Pj2) + "_";
					SvcStrPkgN(PPfx2 + "n" + std::to_string(FromA), FP);
					SvcStrPkgN(CPfx + "n" + std::to_string(To), TP);
					SvcStrPkg("replace", 7, KP2);
					// 若投递源是待启发问题节点自身派生的前置专属筛选方案（如 RealCalc 门控抛出的 CalcRealCalcFilter），
					// 标记 suppressJoin=1，避免筛选辅助子链在原问题尚未被真正替换完成前就向后继节点画汇聚边。
					bool IsAuxFilterPost = (!FromMI.empty() && !IsPostMapMI(FromMI) && FromMI != C.Key);
					SvcUIntPkg(IsAuxFilterPost ? 1u : 0u, SJ);
					SvcObjPkg({ {"from",&FP},{"to",&TP},{"kind",&KP2},{"suppressJoin",&SJ} }, E);
					LinkEs.push_back(E);
					MergedE.push_back(E);
					ReleaseElementFunction(EmptyElement, FP);
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, KP2);
					ReleaseElementFunction(EmptyElement, SJ);
					Builds[cj].ParentKey = Builds[Pj2].Key;
					continue;
				}
			}
			// 图内启发占位（Untractable）一对一替换归属：
			// 1) 优先按本次构建记录的真实被替换槽位 C.ReplaceAddr 在 cj 之前的最近父链中精确匹配并标记 Replaced=true；
			// 2) 若无 ReplaceAddr，则按序消费首个尚未被替换的同名启发占位，杜绝串行多次抛出同名问题时全部挂到首个节点。
			bool LinkedInPlace = false;
			if (C.ReplaceAddr != UINT_MAX) {
				for (int pj = (int)cj - 1; pj >= 0 && !LinkedInPlace; pj--) {
					std::string PPfx = "c" + std::to_string(pj) + "_";
					for (auto& S : Builds[pj].Snaps) {
						if (S.Replaced || !(S.Flags & 0x100) || S.MI != C.Key || S.Addr != C.ReplaceAddr) continue;
						S.Replaced = true;
						Element FP, TP, KP2, E;
						SvcStrPkgN(PPfx + "n" + std::to_string(S.Addr), FP);
						SvcStrPkgN(CPfx + "n" + std::to_string(To), TP);
						SvcStrPkg("replace", 7, KP2);
						SvcObjPkg({ {"from",&FP},{"to",&TP},{"kind",&KP2} }, E);
						LinkEs.push_back(E);
						MergedE.push_back(E);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, TP);
						ReleaseElementFunction(EmptyElement, KP2);
						Builds[cj].ParentKey = Builds[pj].Key;
						LinkedInPlace = true;
						break;
					}
				}
			}
			for (unsigned int pj = 0; pj < cj && !LinkedInPlace; pj++) {
				std::string PPfx = "c" + std::to_string(pj) + "_";
				for (auto& S : Builds[pj].Snaps) {
					if (S.Replaced || !(S.Flags & 0x100) || S.MI != C.Key) continue;
					S.Replaced = true;
					Element FP, TP, KP2, E;
					SvcStrPkgN(PPfx + "n" + std::to_string(S.Addr), FP);
					SvcStrPkgN(CPfx + "n" + std::to_string(To), TP);
					SvcStrPkg("replace", 7, KP2);
					SvcObjPkg({ {"from",&FP},{"to",&TP},{"kind",&KP2} }, E);
					LinkEs.push_back(E);
					MergedE.push_back(E);
					ReleaseElementFunction(EmptyElement, FP);
					ReleaseElementFunction(EmptyElement, TP);
					ReleaseElementFunction(EmptyElement, KP2);
					Builds[cj].ParentKey = Builds[pj].Key;
					LinkedInPlace = true;
					break;
				}
			}
		}
		Element LnkArr;
		{
			std::vector<Element*> LV;
			for (auto& E : LinkEs) LV.push_back(&E);
			SvcArrPkg(LV, LnkArr);
		}

Element ChArr, NArr, EArr, CntArr;
		{
			std::vector<Element*> CV;
			for (auto& E : ChainObjs) CV.push_back(&E);
			SvcArrPkg(CV, ChArr);
		}
		{
			std::vector<Element*> NV;
			for (auto& E : MergedN) if (E.KeySpace != nullptr) NV.push_back(&E);
			SvcArrPkg(NV, NArr);
			std::vector<Element*> EV;
			for (auto& E : MergedE) if (E.KeySpace != nullptr) EV.push_back(&E);
			SvcArrPkg(EV, EArr);
		}
		{
			std::vector<Element> CStore(9);
			std::vector<Element*> CV;
			for (int I = 0; I < 9; I++) {
				Element SP, SXP, CP;
				SvcStrPkg(StateName[I], (unsigned int)strlen(StateName[I]), SP);
				SvcStrPkgN(StateText[I], SXP);
				SvcUIntPkg(StateCnt[I], CP);
				SvcObjPkg({ {"state",&SP},{"stateText",&SXP},{"count",&CP} }, CStore[I]);
				ReleaseElementFunction(EmptyElement, SP);
				ReleaseElementFunction(EmptyElement, SXP);
				ReleaseElementFunction(EmptyElement, CP);
				CV.push_back(&CStore[I]);
			}
			SvcArrPkg(CV, CntArr);
			for (auto& E : CStore) ReleaseElementFunction(EmptyElement, E);
		}
		extern const std::set<std::string>& SvcPostCatalogKeys();

		// catalog: EVERY postable solution key (allow-list filtered) plus its
		// live chain state. chains[]/links[] is progressive -- it only shows what
		// was posted and built -- so a reviewer cannot distinguish "absent because
		// never posted" from "absent because not implemented". catalog closes that
		// gap: state=="idle" means postable but not exercised in this run.
		Element CatArr;
		{
			std::map<std::string, std::string> Live;
			std::map<std::string, std::string> ParentOf;
			for (auto& B : Builds) {
				Live[B.Key] = B.HasPost ? "posted" : "built";
				if (!B.ParentKey.empty()) ParentOf[B.Key] = B.ParentKey;
			}
			std::vector<std::string> Keys;
			for (auto& KV : Live) Keys.push_back(KV.first);
			for (auto& K : SvcPostCatalogKeys()) {
				if (Live.find(K) == Live.end()) Keys.push_back(K);
			}
			std::sort(Keys.begin(), Keys.end());
			std::vector<Element> Store(Keys.size() * 3);
			std::vector<Element> Objs(Keys.size());
			std::vector<Element*> OV;
			for (size_t KI = 0; KI < Keys.size(); KI++) {
				SvcStrPkgN(Keys[KI], Store[KI * 3]);
				auto IT = Live.find(Keys[KI]);
				SvcStrPkgN(IT == Live.end() ? "idle" : IT->second.c_str(),
					Store[KI * 3 + 1]);
				// parent：投递它的父任务键（根任务/未投递项为空）。前端用
				// 这一列画「谁指向这个父任务」，空值等价于「悬空父任务」。
				auto PT = ParentOf.find(Keys[KI]);
				SvcStrPkgN(PT == ParentOf.end() ? "" : PT->second.c_str(),
					Store[KI * 3 + 2]);
				SvcObjPkg({ {"key",&Store[KI * 3]},
					{"state",&Store[KI * 3 + 1]},
					{"parent",&Store[KI * 3 + 2]} }, Objs[KI]);
				OV.push_back(&Objs[KI]);
			}
			SvcArrPkg(OV, CatArr);
			for (auto& E : Objs) ReleaseElementFunction(EmptyElement, E);
			for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
		}
		Element SrcP;
		SvcStrPkgN("Service KRSPDZ engine", SrcP);
		SvcObjPkg({ {"source",&SrcP},{"chains",&ChArr},{"nodes",&NArr},
			{"edges",&EArr},{"links",&LnkArr},{"counts",&CntArr},
			{"catalog",&CatArr} }, Range);
		ReleaseElementFunction(EmptyElement, CatArr);
		ReleaseElementFunction(EmptyElement, SrcP);
		ReleaseElementFunction(EmptyElement, ChArr);
		ReleaseElementFunction(EmptyElement, LnkArr);
		ReleaseElementFunction(EmptyElement, NArr);
		ReleaseElementFunction(EmptyElement, EArr);
		ReleaseElementFunction(EmptyElement, CntArr);
		for (auto& E : ChainObjs) ReleaseElementFunction(EmptyElement, E);
		for (auto& E : MergedN) ReleaseElementFunction(EmptyElement, E);
		for (auto& E : MergedE) ReleaseElementFunction(EmptyElement, E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {KRSPDZ 元素, served UInt 元素}：读引擎状态 → 轮询机卡片。
	bool ServiceInspectMachineFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;

		Element& Engine = GetEleOrder(Domain, 0);
		unsigned int Served = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		// Domain[2]（可选）driven 标志：宿主是否已把引擎投入 RecursionMain 轮转。
		// 未驱动时引擎只是装配体，问答流图为空属正常状态。
		bool Driven = GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).Size == sizeof(unsigned int) &&
			GetUIntElement(GetEleOrder(Domain, 2)) != 0;

		bool Exited = false;
		if (GetEleOrderSize(Engine) > KRSPDZ_Exit) {
			Element& Ex = GetEleOrder(Engine, KRSPDZ_Exit);
			Exited = Ex.KeySpace != nullptr && Ex.Size > 0 && Ex.KeySpace[0] != 0;
		}
		unsigned int InFlight = QuestionFlowExecInFlight(Engine);

		// QFM 节点地址反查表 + 轮询机管理（PDManager）逐台枚举。
		// PD[PD_QuestionNode] 是绑定节点元素的共享视图（KeySpace 同指针），
		// 扫 QFM 页表建立 KeySpace→节点地址 映射，把每台在册轮询机绑定回流图
		// 节点——轮询机数据一律取自零轮询机的轮询机管理，不从节点状态推导。
		unsigned int Allocated = 0;
		unsigned int PoolPage = 0, PoolEnd = 0, PoolEmpty = 0;
		unsigned int ChainFE[8] = { 0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,
			0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF };
		std::vector<Element> UStore;
		{
			std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			using namespace PollingDriven_Struct;
			using namespace PollingDrivenManager_Struct;

			std::vector<std::pair<const char*, unsigned int>> NodeKey;
			if (GetEleOrderSize(Engine) > KRSPDZ_QuestionMap) {
				Element& QFM = GetEleOrder(Engine, KRSPDZ_QuestionMap);
				if (ElementOrderSetTest(QFM, ElementOrderSet) &&
					GetEleOrderSize(QFM) > QFM_Parameter) {
					Element& Prm = GetEleOrder(QFM, QFM_Parameter);
					if (ElementOrderSetTest(Prm, ElementOrderSet) &&
						GetEleOrderSize(Prm) > QFM_End) {
						unsigned int QPage =
							GetUIntElement(GetEleOrder(Prm, QFM_PageSize));
						Allocated = GetUIntElement(GetEleOrder(Prm, QFM_End));
						// 四条状态链头尾指针直读——链头指向死槽即孤儿链
						// （tractable 节点存在但 AllotPD 空链）的直接证据。
						{
							Element& FE = GetEleOrder(QFM, QFM_FEAddress);
							if (ElementOrderSetTest(FE, ElementOrderSet)) {
								for (unsigned int midC = 0; midC < 8 &&
									midC < GetEleOrderSize(FE); midC++) {
									Element& CE = GetEleOrder(FE, midC);
									if (CE.KeySpace != nullptr &&
										CE.Size == sizeof(unsigned int)) {
										ChainFE[midC] = GetUIntElement(CE);
									}
								}
							}
						}
						Element& Order = GetEleOrder(QFM, QFM_Order);
						if (QPage != 0 &&
							ElementOrderSetTest(Order, ElementOrderSet)) {
							for (unsigned int A = 0; A < Allocated; A++) {
								unsigned int PI = A / QPage;
								if (PI >= GetEleOrderSize(Order)) break;
								Element& Page = GetEleOrder(Order, PI);
								unsigned int Slot = A % QPage;
								if (!ElementOrderSetTest(Page, ElementOrderSet) ||
									Slot >= GetEleOrderSize(Page)) break;
								Element& Node = GetEleOrder(Page, Slot);
								if (Node.KeySpace != nullptr) {
									NodeKey.push_back({ Node.KeySpace, A });
								}
							}
						}
					}
				}
			}

			if (GetEleOrderSize(Engine) > KRSPDZ_PDManager) {
				Element& PDM = GetEleOrder(Engine, KRSPDZ_PDManager);
				if (ElementOrderSetTest(PDM, ElementOrderSet) &&
					GetEleOrderSize(PDM) > PDOrderParameter) {
					Element& PPrm = GetEleOrder(PDM, PDOrderParameter);
					if (ElementOrderSetTest(PPrm, ElementOrderSet) &&
						GetEleOrderSize(PPrm) > PDOrderEmptySize) {
						PoolPage = GetUIntElement(
							GetEleOrder(PPrm, PDOrderPageSize));
						PoolEnd = GetUIntElement(
							GetEleOrder(PPrm, PDOrderEnd));
						PoolEmpty = GetUIntElement(
							GetEleOrder(PPrm, PDOrderEmptySize));
					}
					Element& POrder = GetEleOrder(PDM, PDOrder);
					static const char* PDStateName[4] =
						{ "free", "wait", "active", "processed" };
					static const char* PDStateText[4] = {
						"\xe7\xa9\xba\xe9\x97\xb2",
						"\xe7\xad\x89\xe5\xbe\x85\xe4\xb8\xad",
						"\xe6\x89\xa7\xe8\xa1\x8c\xe4\xb8\xad",
						"\xe5\xb7\xb2\xe5\xae\x8c\xe6\x88\x90" };
					if (PoolPage != 0 &&
						ElementOrderSetTest(POrder, ElementOrderSet)) {
						for (unsigned int A = 0; A < PoolEnd; A++) {
							unsigned int PI = A / PoolPage;
							if (PI >= GetEleOrderSize(POrder)) break;
							Element& PPage = GetEleOrder(POrder, PI);
							unsigned int Slot = A % PoolPage;
							if (!ElementOrderSetTest(PPage, ElementOrderSet) ||
								Slot >= GetEleOrderSize(PPage)) break;
							Element& PD = GetEleOrder(PPage, Slot);
							if (NullElementSetTest(PD, NullElementSet) ||
								!ElementOrderSetTest(PD, ElementOrderSet) ||
								GetEleOrderSize(PD) <= PD_QuestionNode) {
								continue;
							}
							unsigned int PDState = 0;
							Element& StEle = GetEleOrder(PD, PD_State);
							if (StEle.KeySpace != nullptr &&
								StEle.Size == sizeof(unsigned int)) {
								PDState = GetUIntElement(StEle) & 0x3;
							}
							unsigned int NodeAddr = UINT_MAX;
							std::string NodeLabel;
							Element& PDNode = GetEleOrder(PD, PD_QuestionNode);
							if (PDNode.KeySpace != nullptr) {
								for (auto& NK : NodeKey) {
									if (NK.first == PDNode.KeySpace) {
										NodeAddr = NK.second;
										break;
									}
								}
								// 仅当 KeySpace 命中现存节点才读标签——
								// 已移除节点的视图 KeySpace 是悬垂指针。
								if (NodeAddr != UINT_MAX) {
									Element& MiEle =
										GetEleOrder(PDNode, MapInformation);
									if (MiEle.KeySpace != nullptr &&
										MiEle.Size > 0) {
										NodeLabel.assign(MiEle.KeySpace,
											MiEle.Size);
										while (!NodeLabel.empty() &&
											(NodeLabel.back() == '\0' ||
											 NodeLabel.back() == '\n' ||
											 NodeLabel.back() == '\r' ||
											 NodeLabel.back() == ' ')) {
											NodeLabel.pop_back();
										}
									}
								}
							}
							Element IdP, UStP, UTxP, NdP, NlP, U;
							SvcUIntPkg(A, IdP);
							SvcStrPkg(PDStateName[PDState],
								(unsigned int)strlen(PDStateName[PDState]),
								UStP);
							SvcStrPkgN(PDStateText[PDState], UTxP);
							SvcUIntPkg(NodeAddr, NdP);
							SvcStrPkgN(GbkToUtf8(NodeLabel.data(),
								(unsigned int)NodeLabel.size()), NlP);
							SvcObjPkg({ {"id",&IdP},{"state",&UStP},
								{"stateText",&UTxP},{"node",&NdP},
								{"nodeLabel",&NlP} }, U);
							UStore.push_back(U);
							ReleaseElementFunction(EmptyElement, IdP);
							ReleaseElementFunction(EmptyElement, UStP);
							ReleaseElementFunction(EmptyElement, UTxP);
							ReleaseElementFunction(EmptyElement, NdP);
							ReleaseElementFunction(EmptyElement, NlP);
						}
					}
				}
			}
		}
		unsigned int Round = Served != 0 ? Served : Allocated;
		unsigned int PoolLive = PoolEnd >= PoolEmpty ? PoolEnd - PoolEmpty : 0;

		const char* StateName = Exited ? "exited" : (Driven ? "running" : "idle");
		Element NmP, RlP, StP, RdP, ExP, IfP, DvP, PEP, PMP, PGP, PLP, UnP, M;
		SvcStrPkg("KRSPollingDrivenZero", 19, NmP);
		SvcStrPkg("kernel question-flow polling engine", 35, RlP);
		SvcStrPkg(StateName, (unsigned int)strlen(StateName), StP);
		SvcUIntPkg(Round, RdP);
		SvcBoolPkg(Exited, ExP);
		SvcUIntPkg(InFlight, IfP);
		SvcBoolPkg(Driven, DvP);
		SvcUIntPkg(PoolEnd, PEP);
		SvcUIntPkg(PoolEmpty, PMP);
		SvcUIntPkg(PoolPage, PGP);
		SvcUIntPkg(PoolLive, PLP);
		{
			std::vector<Element*> UV;
			for (auto& E : UStore) UV.push_back(&E);
			SvcArrPkg(UV, UnP);
		}
		Element ChnArr;
		{
			std::vector<Element> ChStore;
			for (unsigned int midC = 0; midC < 8; midC++) {
				Element CP;
				SvcUIntPkg(ChainFE[midC], CP);
				ChStore.push_back(CP);
			}
			std::vector<Element*> CV;
			for (auto& E : ChStore) CV.push_back(&E);
			SvcArrPkg(CV, ChnArr);
			for (auto& E : ChStore) ReleaseElementFunction(EmptyElement, E);
		}
		SvcObjPkg({ {"name",&NmP},{"role",&RlP},{"state",&StP},
			{"round",&RdP},{"exit",&ExP},{"inFlight",&IfP},{"driven",&DvP},
			{"poolEnd",&PEP},{"poolEmpty",&PMP},{"poolPage",&PGP},
			{"poolLive",&PLP},{"chains",&ChnArr},{"units",&UnP} }, M);
		ReleaseElementFunction(EmptyElement, ChnArr);

		std::vector<Element*> MV = { &M };
		SvcArrPkg(MV, Range);
		ReleaseElementFunction(EmptyElement, M);
		ReleaseElementFunction(EmptyElement, NmP);
		ReleaseElementFunction(EmptyElement, RlP);
		ReleaseElementFunction(EmptyElement, StP);
		ReleaseElementFunction(EmptyElement, RdP);
		ReleaseElementFunction(EmptyElement, ExP);
		ReleaseElementFunction(EmptyElement, IfP);
		ReleaseElementFunction(EmptyElement, DvP);
		ReleaseElementFunction(EmptyElement, PEP);
		ReleaseElementFunction(EmptyElement, PMP);
		ReleaseElementFunction(EmptyElement, PGP);
		ReleaseElementFunction(EmptyElement, PLP);
		ReleaseElementFunction(EmptyElement, UnP);
		for (auto& E : UStore) ReleaseElementFunction(EmptyElement, E);
		return true;
	}

	// ===== 服务路由表 =====

	// ===== 在途请求门闩 =====
	// 共享槽（SvcPackage 等）被在途方案跨轮引用，任一时刻只允许
	// 一个请求在途：认领置位；ServiceRespond 写完响应即释放。工坊
	// 写类 op 因同一机制天然串行（占用期 RouteFilter 全部拒绝）。

	// {}→Bool：门闩当前状态（busy=true 时 RouteFilter 输出哨兵）。
	bool ServiceGateBusyFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		MakeBool(SvcRequestBusyUntil.load() > GetTickCount64(), Range);
		return true;
	}

	// {found}→Bool：found 为真即在途置位（C++ 内原子，无读改写竞争）。
	bool ServiceGateMarkFunction(Element& Domain, Element& Range)
	{
		bool Found = ElementOrderSetTest(Domain, ElementOrderSet) &&
			GetEleOrderSize(Domain) > 0 &&
			GetEleOrder(Domain, 0).KeySpace != nullptr &&
			GetEleOrder(Domain, 0).Size != 0 &&
			GetEleOrder(Domain, 0).KeySpace[0] != 0;
		if (Found) {
			SvcRequestBusyUntil.store(GetTickCount64() + SvcRequestBusyMs);
		}
		MakeBool(SvcRequestBusyUntil.load() > GetTickCount64(), Range);
		return true;
	}


	// 档案 SI 段 → 库文件夹（旧版段址回退通道）。
	inline const char* SvcRouteLibFolder(unsigned int ArchiveSI)
	{
		switch (ArchiveSI & 0xFFFF0000) {
		case 0x20000: return "..\\..\\KRS\\Bootstrap_KRS\\";
		case 0x70000: return "..\\..\\KRS\\Constant_KRS\\";
		case 0x80000: return "..\\..\\KRS\\Service_KRS\\";
		case 0x90000: return "..\\..\\KRS\\Context_KRS\\";
		case 0xA0000: return "..\\..\\KRS\\Workshop_KRS\\";
		case 0xB0000: return "..\\..\\KRS\\Assist_KRS\\";
		case 0x220000: return "..\\..\\KRS\\Epi_InquiryMethods_KRS\\";
		case 0x250000: return "..\\..\\KRS\\Filter_KRS\\";
		case 0x2A0000: return "..\\..\\KRS\\Math_KRS\\";
		}
		static thread_local std::string DynFolder;
		DynFolder.clear();
		if (ArchiveSI >= 0x10000u) {
			Element UIntE, SIEle, FolderView;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = ArchiveSI & 0xFFFF0000u;
			UIntToSuperIndexFunction(UIntE, SIEle);
			ZeroElementFunction(EmptyElement, FolderView);
			try { ReadKRSFolderDictionariesFunction(SIEle, FolderView); }
			catch (...) { ZeroElementFunction(EmptyElement, FolderView); }
			if (FolderView.KeySpace != nullptr && FolderView.Size != 0) {
				DynFolder.assign(FolderView.KeySpace, FolderView.Size);
				while (!DynFolder.empty() && (DynFolder.back() == 0 ||
					DynFolder.back() == '/' || DynFolder.back() == (char)0x5C)) {
					DynFolder.pop_back();
				}
				DynFolder += "\\";
			}
			ZeroElementFunction(EmptyElement, FolderView);
			ReleaseElementFunction(EmptyElement, SIEle);
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		if (!DynFolder.empty()) return DynFolder.c_str();
		return "..\\..\\KRS\\Service_KRS\\";
	}

	// 统一知识库 anchorUid → 库文件夹（0基知识库路由直读通道）。
	static const char* SvcRouteLibFolderByUid(unsigned int TargetAnchorUid, unsigned int FallbackArchiveSI = 0)
	{
		if (TargetAnchorUid == 0) return SvcRouteLibFolder(FallbackArchiveSI);
		switch (TargetAnchorUid) {
		case 65536u: return "..\\..\\KRS\\KRS_Base\\";
		case 65595u: return "..\\..\\KRS\\Bootstrap_KRS\\";
		case 65622u: return "..\\..\\KRS\\Constant_KRS\\";
		case 65623u: return "..\\..\\KRS\\Service_KRS\\";
		case 65628u: return "..\\..\\KRS\\Context_KRS\\";
		case 65629u: return "..\\..\\KRS\\Workshop_KRS\\";
		case 65630u: return "..\\..\\KRS\\Assist_KRS\\";
		case 66047u: return "..\\..\\KRS\\Epi_InquiryMethods_KRS\\";
		case 66050u: return "..\\..\\KRS\\Filter_KRS\\";
		case 66055u: return "..\\..\\KRS\\Math_KRS\\";
		}
		static std::recursive_mutex s_UidCatMutex;
		static std::map<unsigned int, std::string> s_UidFolderMap;
		static thread_local std::string s_TlsFolder;
		auto LoadCatalog = [&]() {
			const char* Paths[2] = {
				"..\\..\\KRS\\Data\\KB_Registry\\kb_catalog.json",
				"KRS\\Data\\KB_Registry\\kb_catalog.json"
			};
			for (int Pi = 0; Pi < 2; ++Pi) {
				std::ifstream In(Paths[Pi], std::ios::binary);
				if (!In.is_open()) continue;
				std::string Txt((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
				size_t Pos = 0;
				while ((Pos = Txt.find("\"kbId\"", Pos)) != std::string::npos) {
					size_t C1 = Txt.find(':', Pos + 6);
					size_t Q1 = (C1 != std::string::npos) ? Txt.find('"', C1 + 1) : std::string::npos;
					size_t Q2 = (Q1 != std::string::npos) ? Txt.find('"', Q1 + 1) : std::string::npos;
					if (Q2 == std::string::npos) break;
					std::string KbId = Txt.substr(Q1 + 1, Q2 - Q1 - 1);
					size_t NextKb = Txt.find("\"kbId\"", Q2 + 1);
					size_t Lim = (NextKb != std::string::npos) ? NextKb : Txt.size();
					size_t UPos = Txt.find("\"anchorUid\"", Q2 + 1);
					if (UPos != std::string::npos && UPos < Lim) {
						size_t UC = Txt.find(':', UPos + 11);
						if (UC != std::string::npos && UC < Lim) {
							unsigned int Uid = (unsigned int)strtoul(Txt.c_str() + UC + 1, nullptr, 10);
							if (Uid != 0 && !KbId.empty()) {
								s_UidFolderMap[Uid] = "..\\..\\KRS\\" + KbId + "\\";
							}
						}
					}
					Pos = Q2 + 1;
				}
				break;
			}
		};
		std::lock_guard<std::recursive_mutex> Lk(s_UidCatMutex);
		auto It = s_UidFolderMap.find(TargetAnchorUid);
		if (It == s_UidFolderMap.end()) {
			LoadCatalog();
			It = s_UidFolderMap.find(TargetAnchorUid);
		}
		if (It != s_UidFolderMap.end()) {
			s_TlsFolder = It->second;
			return s_TlsFolder.c_str();
		}
		return "..\\..\\KRS\\Service_KRS\\";
	}

	bool ServiceRouteEntriesRead(std::vector<ServiceRouteEntry>& Out)
	{
		Element Obj;
		if (!SvcObjIO::ReadMergedObjectRecord("..\\..\\KRS\\Service_KRS\\merged.txt",
				ServiceIntentionalitySuperIndex::ISIOffset + 47, Obj) &&
			!SvcObjIO::ReadObjectFile("..\\..\\KRS\\Service_KRS\\47.txt", Obj) &&
			!SvcObjIO::ReadObjectFile("..\\..\\KRS\\Service_KRS\\524335.txt", Obj) &&
			!SvcObjIO::ReadMergedObjectRecord("..\\..\\KRS\\Service_KRS\\merged.txt",
				0x80000u + 47u, Obj)) {
			return false;
		}
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		bool Found = SvcObjIO::ObjectReadSlot(Obj,
			ServiceIntentionalitySuperIndex::ISIOffset +
				ServiceIntentionalitySuperIndex::CannedData, Mat);
		if (!Found) {
			Found = SvcObjIO::ObjectReadSlot(Obj, 0x80000u + 2u, Mat);
		}
		if (!Found || Mat.KeySpace == nullptr ||
			Mat.Size < sizeof(unsigned int)) {
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			return false;
		}
		char* Cur = Mat.KeySpace;
		char* End = Mat.KeySpace + Mat.Size;
		if (Mat.Size >= 12 && memcmp(Cur, "SVRT", 4) == 0) {
			unsigned int Ver = *(unsigned int*)(Cur + 4);
			unsigned int N = *(unsigned int*)(Cur + 8);
			Cur += 12;
			if (Ver == 2) {
				for (unsigned int midI = 0; midI < N && Cur < End; midI++) {
					if (Cur + 4 > End) break;
					unsigned int NL = *(unsigned int*)Cur; Cur += 4;
					if (Cur + NL + 12 > End) break;
					ServiceRouteEntry E;
					E.Op.assign(Cur, NL);
					while (!E.Op.empty() && E.Op.back() == '\0') E.Op.pop_back();
					Cur += NL;
					E.TargetAnchorUid = *(unsigned int*)Cur; Cur += 4;
					E.ArchiveSI = *(unsigned int*)Cur; Cur += 4;
					E.Flags = *(unsigned int*)Cur; Cur += 4;
					Out.push_back(E);
				}
			}
		}
		else {
			unsigned int N = *(unsigned int*)Cur; Cur += 4;
			for (unsigned int midI = 0; midI < N && Cur < End; midI++) {
				if (Cur + 4 > End) break;
				unsigned int NL = *(unsigned int*)Cur; Cur += 4;
				if (Cur + NL + 8 > End) break;
				ServiceRouteEntry E;
				E.Op.assign(Cur, NL);
				while (!E.Op.empty() && E.Op.back() == '\0') E.Op.pop_back();
				Cur += NL;
				E.TargetAnchorUid = 0;
				E.ArchiveSI = *(unsigned int*)Cur; Cur += 4;
				E.Flags = *(unsigned int*)Cur; Cur += 4;
				Out.push_back(E);
			}
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return true;
	}

	// 物化路由条目 SLM：档案直读（TargetAnchorUid → 文件夹，0基 KRSOffset=0）。
	static bool SvcRouteLoadSLM(unsigned int TargetAnchorUid, unsigned int ArchiveSI, Element& SLM)
	{
		try {
			const char* Folder = SvcRouteLibFolderByUid(TargetAnchorUid, ArchiveSI);
			unsigned int KRSOff = (TargetAnchorUid == 65536u) ? 0x10000u :
				(TargetAnchorUid == 0u ? (ArchiveSI & 0xFFFF0000u) : 0u);
			if (SolutionArchiveReadFromFolder(Folder, KRSOff, ArchiveSI, SLM)) {
				return true;
			}
		}
		catch (...) {
		}
		return false;
	}

	// 向路由序追加一项 {名, SLM, 标志}：定长序不可长，整体重建扩容。
	static void SvcRouteAppend(Element& Routes, const char* Name,
		Element& SLM, unsigned int Flags)
	{
		unsigned int OldSize = ElementOrderSetTest(Routes, ElementOrderSet) ?
			GetEleOrderSize(Routes) : 0;
		Element U;
		MakeUInt(OldSize + 1, U);
		Element NewOrder;
		UIntNewElementOrderFunction(U, NewOrder);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int midI = 0; midI < OldSize; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(Routes, midI);
			ZeroElementFunction(EmptyElement, GetEleOrder(Routes, midI));
		}
		Routes &= NewOrder;

		Element Entry;
		MakeUInt(3, U);
		UIntNewElementOrderFunction(U, Entry);
		ReleaseElementFunction(EmptyElement, U);
		Element NameEl;
		MakeBytes(Name, (unsigned int)strlen(Name) + 1, NameEl);
		GetEleOrder(Entry, 0) &= NameEl;
		GetEleOrder(Entry, 1) &= SLM;
		Element FlagEl;
		MakeUInt(Flags, FlagEl);
		GetEleOrder(Entry, 2) &= FlagEl;
		GetEleOrder(Routes, OldSize) &= Entry;
	}

	bool ServiceRouteLoadFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		ZeroElementFunction(EmptyElement, Range);
		Element U0;
		MakeUInt(0, U0);
		UIntNewElementOrderFunction(U0, Range);
		ReleaseElementFunction(EmptyElement, U0);

		// 首项固定 ServiceLoop（pair0，BuildKeyed 最后构建）。
		{
			if (SvcRouteDiagOn()) { fprintf(stderr, "[RL] s%d\n", 1); fflush(stderr); }
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(65623u, 40u, SLM)) {
				SvcRouteAppend(Range, "ServiceLoop", SLM, SvcRouteFlagInfra);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}
		if (SvcRouteDiagOn()) { fprintf(stderr, "[RL] s%d\n", 2); fflush(stderr); }
		std::vector<ServiceRouteEntry> Entries;
		ServiceRouteEntriesRead(Entries);
		if (SvcRouteDiagOn()) { fprintf(stderr, "[RL] s%d\n", 3); fflush(stderr); }
		for (auto& E : Entries) {
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(E.TargetAnchorUid, E.ArchiveSI, SLM)) {
				SvcRouteAppend(Range, E.Op.c_str(), SLM, E.Flags);
				if (SvcRouteDiagOn()) {
					fprintf(stderr, "[SvcRoute] %s uid=%u si=%u loaded\n",
						E.Op.c_str(), E.TargetAnchorUid, E.ArchiveSI);
					fflush(stderr);
				}
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				fprintf(stderr, "[SvcRoute] %s uid=%u si=%u LOAD-FAILED folder=%s\n",
					E.Op.c_str(), E.TargetAnchorUid, E.ArchiveSI,
					SvcRouteLibFolderByUid(E.TargetAnchorUid, E.ArchiveSI));
				fflush(stderr);
			}
		}
		// 末项固定 ServiceDefault（未知 op 兜底）。
		{
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(65623u, 43u, SLM)) {
				SvcRouteAppend(Range, "ServiceDefault", SLM, SvcRouteFlagInfra);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}
		return true;
	}

	bool ServiceRouteFilterFunction(Element& Domain, Element& Range)
	{
		Element& Routes = GetEleOrder(Domain, 0);
		// Domain[1] 兼容位（.lan 仍传 WriteBusy 槽）已弃用——门闩直接读
		// C++ 原子量：槽往返会被并发节点的槽写撕读（Common 槽非锁保护）。
		bool WriteBusy = SvcRequestBusyUntil.load() > GetTickCount64();
		// 门闩占用 → 哨兵过滤，本轮全部 op 拒绝（请求留在目录）。
		if (WriteBusy) {
			MakeBytes("service.__none__", 19, Range);
			return true;
		}

		std::string List;
		if (ElementOrderSetTest(Routes, ElementOrderSet)) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(Routes); midI++) {
				Element& E = GetEleOrder(Routes, midI);
				if (!ElementOrderSetTest(E, ElementOrderSet) ||
					GetEleOrderSize(E) < 3) {
					continue;
				}
				Element& F = GetEleOrder(E, 2);
				unsigned int Flags = F.Size == sizeof(unsigned int) ?
					GetUIntElement(F) : 0;
				if (Flags & SvcRouteFlagInfra) continue;
				if (WriteBusy && (Flags & SvcRouteFlagWrite)) continue;
				Element& Nm = GetEleOrder(E, 0);
				if (Nm.KeySpace == nullptr || Nm.Size == 0) continue;
				std::string EntryOp(Nm.KeySpace, Nm.Size);
				while (!EntryOp.empty() && EntryOp.back() == '\0')
					EntryOp.pop_back();
				if (EntryOp.empty()) continue;
				if (!List.empty()) List += ',';
				List += EntryOp;
			}
		}
		// 空过滤语义=不过滤（见 ClaimRequestFileFiltered），必须给哨兵。
		if (List.empty()) List = "service.__none__";
		MakeBytes(List.c_str(), (unsigned int)List.size() + 1, Range);
		return true;
	}

	bool ServiceRouteMatchFunction(Element& Domain, Element& Range)
	{
		Element OpValue;
		ZeroElementFunction(EmptyElement, OpValue);
		std::string OpField = "op";
		ExtractField(GetEleOrder(Domain, 0), OpField, OpValue);
		std::string Op;
		if (OpValue.KeySpace != nullptr && OpValue.Size > 0) {
			Op.assign(OpValue.KeySpace, OpValue.Size);
			while (!Op.empty() && Op.back() == '\0') Op.pop_back();
		}
		ReleaseElementFunction(EmptyElement, OpValue);

		Element& Routes = GetEleOrder(Domain, 1);
		std::string Hit = "ServiceDefault";
		if (ElementOrderSetTest(Routes, ElementOrderSet) && !Op.empty()) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(Routes); midI++) {
				Element& E = GetEleOrder(Routes, midI);
				if (!ElementOrderSetTest(E, ElementOrderSet) ||
					GetEleOrderSize(E) < 3) {
					continue;
				}
				Element& F = GetEleOrder(E, 2);
				unsigned int Flags = F.Size == sizeof(unsigned int) ?
					GetUIntElement(F) : 0;
				if (Flags & SvcRouteFlagInfra) continue;
				Element& Nm = GetEleOrder(E, 0);
				if (Nm.KeySpace == nullptr || Nm.Size == 0) continue;
				std::string EntryOp(Nm.KeySpace, Nm.Size);
				while (!EntryOp.empty() && EntryOp.back() == '\0')
					EntryOp.pop_back();
				if (EntryOp == Op) { Hit = EntryOp; break; }
			}
		}
		MakeBytes(Hit.c_str(), (unsigned int)Hit.size() + 1, Range);
		return true;
	}

	// SLM 的异构内部结构深拷贝会 AV（已有 OPAV/RAP 实证）。
	// DeepCopyElementFunction 碰到这种对象时抛的是 SEH 而不是 C++ 异常，
	// 所以调用处的 catch(...) 接不住，直接把整个 step 打断。
	// 这里用 SEH 壳把它包住，失败时由调用方回退到浅绑定。
	__declspec(noinline) static bool SvcRouteDeepCopyGuarded(Element& Src, Element& Dst)
	{
		__try { DeepCopyElementFunction(Src, Dst); return true; }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}

	bool ServiceRouteDomainFunction(Element& Domain, Element& Range)
	{
		Element& Routes = GetEleOrder(Domain, 1);
		// 路由表按**容量**建（256 槽 × sizeof(Element)），元素个数恒为
		// 4096 —— 但真正登记过的只有前 gDbgRoutesCount 个。旧写法把整个
		// 容量当条目数扫，于是 badshape=4080、[RT] names 后半段全是
		// `<badN>`，BKDom 的宽度也只取决于"扫到多少"，与真实条目无关。
		// 条目是**前缀连续**的（登记只追加不挖洞），故扫到第一个不满
		// 2 个子槽的槽即可停。
		unsigned int Cap = ElementOrderSetTest(Routes, ElementOrderSet) ?
			GetEleOrderSize(Routes) : 0;
		// 全容量 256 槽仅 4KB 头结构，直接扫满 Cap 并由下方 Valid 循环过滤无效/空槽，
		// 避免中间任何空洞或退休槽截断后续新登记的路由。
		unsigned int N = Cap;
		// Compact valid {key,SLM} pairs: sparse route slots would leave
		// empty elements in BKDom, and PDExecProbe stage-7 treats any
		// empty domain element as an unbound leaf and skips the map.
		unsigned int Valid = 0;
		for (unsigned int midI = 0; midI < N; midI++) {
			Element& E = GetEleOrder(Routes, midI);
			if (!ElementOrderSetTest(E, ElementOrderSet) ||
				GetEleOrderSize(E) < 2) continue;
			if (NullElementSetTest(GetEleOrder(E, 0), NullElementSet) ||
				GetEleOrder(E, 0).KeySpace == nullptr ||
				NullElementSetTest(GetEleOrder(E, 1), NullElementSet) ||
				GetEleOrder(E, 1).KeySpace == nullptr) continue;
			Valid++;
		}
		{
			// ä¸¤è·¯åå¼è®°ï¼Routes æ¯èæ¬ä¼ è¿æ¥ç DbgRoutesï¼BC æ¯ BCRã
			// æ­¤ååªç BCï¼valid=0 æ¶åä¸æ¸âè·¯ç±è¡¨æ²¡ä¼ è¿æ¥âåâä¼ è¿æ¥ä½æ¡ç®ä¸åæ ¼âã
			unsigned int BadShape = 0, BadKey = 0, BadVal = 0;
			for (unsigned int mi = 0; mi < N; mi++) {
				Element& E = GetEleOrder(Routes, mi);
				if (!ElementOrderSetTest(E, ElementOrderSet) || GetEleOrderSize(E) < 2) { BadShape++; continue; }
				if (GetEleOrder(E, 0).KeySpace == nullptr) { BadKey++; continue; }
				if (GetEleOrder(E, 1).KeySpace == nullptr) { BadVal++; continue; }
			}
			if (SvcRouteDiagOn()) {
				fprintf(stderr, "[RTD] routes n=%u valid=%u badshape=%u badkey=%u badval=%u rks=%p%c",
					N, Valid, BadShape, BadKey, BadVal, (void*)Routes.KeySpace, 10);
				fflush(stderr);
			}
		}
		Element U;
		// ★ 交付形状：**一个**元素。
		//
		// `.lan` 每个节点只能声明**一个**输出名（`ServiceRouteDomain
		// ( BCR DbgRoutes Engine ACM ) BKDom`），解决方案工厂据此在
		// 节点 Range 里建**一个**输出叶。旧口径在这里建三元序
		// `{BCR, BKDom, Engine}`，算子输出 3 槽而输出叶只有 1 个：
		// 派单收尾按 1 个叶写回，写进 EES 的是那 3 槽序的**描述符本身**
		// （48B = 3×sizeof(Element)），而不是 BKDom 的内容——
		// 实证 `[PDT] [1] sz=512`（算子输出正确）对
		// `[RETS] rsz=48 k1=BKDom`（写回 48B）。
		//
		// 正确的分层是用户指出的那一层：**元素内部布局**由生产方与
		// 消费方自行约定，与 `.lan` 的实参表无关。因此把三样东西
		// 打包进**一个**序里：
		//     [0]            = BCR        （捕获结果，便于直接回写）
		//     [1 .. 1+2N-1]  = {键, SLM} × N
		//     [1+2N]         = Engine
		// 消费端 `BootstrapBuildKeyedSolution` 按同一约定拆开
		// （`[BKE] expand` 分支）。
		// `+ 2`：尾部两格分别是 Engine 与 ACM。压缩域必须在元素内部
		// 携带地址分配器——`BootstrapBuildKeyedSolution` 在
		// `BsBuildInspireGuarded` 的 `askaddr` 段之后就会用分配器扩图，
		// 空分配器直接 AV（实测 `[BBI] guarded-fail code=0xC0000005`
		// 紧跟在 `[BBS] askaddr` 之后，构建一次都完不成）。
		MakeUInt(1 + Valid * 2 + 2, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		if (SvcRouteDiagOn()) {
			Element& BC = GetEleOrder(Domain, 0);
			fprintf(stderr, "[RTD] bcr-in sz=%u isord=%d ks=%p dsz=%u\n",
				ElementOrderSetTest(BC, ElementOrderSet) ? GetEleOrderSize(BC) : 0,
				(int)ElementOrderSetTest(BC, ElementOrderSet), (void*)BC.KeySpace,
				(unsigned)BC.Size);
			fflush(stderr);
		}
		try { DeepCopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, 0)); }
		catch (...) { GetEleOrder(Range, 0) |= GetEleOrder(Domain, 0); }
		// ★ 必须**写回** BCR：Range[0] 拿到的是 BCR 的副本，而脚本里
		// BCR 是 Common 共享槽——捕获器写在 Range 上的垫底/命中项
		// 只有写回之后才对下一轮可见。旧口径只拷不写，BCR 永远停在
		// 首次播种的空白项上：交付出去的 BCR 长度是 4（空序描述符），
		// BootstrapConstructSolution 读到 `bcr n=0`，BK 拿到空 BCR 后
		// 在 BootstrapBuildKeyedSolution 里踩 AV。
		{
			Element& R0 = GetEleOrder(Range, 0);
			Element& BCSlot = GetEleOrder(Domain, 0);
			if (R0.KeySpace != nullptr) {
				bool Owned = false;
				try {
					Element BC;
					DeepCopyElementFunction(R0, BC);
					ZeroElementFunction(EmptyElement, BCSlot);
					BCSlot &= BC;
					Owned = true;
				}
				catch (...) { Owned = false; }
				if (!Owned) {
					fprintf(stderr, "[RTD] bcr write-back failed%c", 10);
					fflush(stderr);
				}
			}
		}
		if (SvcRouteDiagOn()) {
			fprintf(stderr, "[RTD] out r0ks=%p r0sz=%u bcks=%p\n",
				(void*)GetEleOrder(Range, 0).KeySpace,
				GetEleOrder(Range, 0).Size,
				(void*)GetEleOrder(Domain, 0).KeySpace);
			fflush(stderr);
			char PB[512]; unsigned int PP = 0;
			PP += (unsigned int)sprintf_s(PB + PP, sizeof(PB) - PP, "[RT] valid=%u:", Valid);
			for (unsigned int ri = 0; ri < N && PP < sizeof(PB) - 40; ri++) {
				Element& RE = GetEleOrder(Routes, ri);
				if (!ElementOrderSetTest(RE, ElementOrderSet) || GetEleOrderSize(RE) < 2) continue;
				Element& RK = GetEleOrder(RE, 0);
				if (RK.KeySpace == nullptr) continue;
				unsigned int KL = RK.Size;
				while (KL > 0 && (RK.KeySpace[KL - 1] == 0 || RK.KeySpace[KL - 1] == 10)) KL--;
				if (KL == 0) continue;
				Element& RS = GetEleOrder(RE, 1);
				PP += (unsigned int)sprintf_s(PB + PP, sizeof(PB) - PP,
					" %.*s[s%d/k%d]", (int)KL, RK.KeySpace,
					(int)(RS.KeySpace != nullptr),
					(int)(GetEleOrderSize(RE) >= 2));
			}
			fprintf(stderr, "%s%c", PB, 10);
			fflush(stderr);
		}
		if (SvcRouteDiagOn()) {
			// Route-table fingerprint: a key the caller registered but that is
			// ABSENT here means ServiceRouteDomain dropped it, and
			// BootstrapBuildKeyedSolution then falls back to the BSDM
			// dictionary -- which can carry a STALE archived solution for the
			// same name and build the wrong graph entirely.
			char RB[768]; unsigned int RP = 0;
			RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "[RTD] names=");
			for (unsigned int ri = 0; ri < N && RP < sizeof(RB) - 64; ri++) {
				Element& RE = GetEleOrder(Routes, ri);
				if (!ElementOrderSetTest(RE, ElementOrderSet) ||
					GetEleOrderSize(RE) < 2) {
					RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "<bad%u> ", ri);
					continue;
				}
				Element& RN = GetEleOrder(RE, 0);
				Element& RS = GetEleOrder(RE, 1);
				if (RN.KeySpace == nullptr || RN.Size == 0) {
					RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "<noname%u> ", ri);
					continue;
				}
				unsigned int RL = RN.Size;
				while (RL > 0 && RN.KeySpace[RL - 1] == 0) RL--;
				for (unsigned int rc = 0; rc < RL && RP < sizeof(RB) - 64; rc++)
					RB[RP++] = (RN.KeySpace[rc] >= 32 && RN.KeySpace[rc] < 127) ?
						RN.KeySpace[rc] : '?';
				RP += (unsigned int)sprintf_s(RB + RP, sizeof(RB) - RP, "%s ",
					RS.KeySpace != nullptr ? "" : "<noslm>");
			}
			RB[RP++] = 10; RB[RP] = 0;
			fputs(RB, stderr); fflush(stderr);
		}
		// 键对从 [1] 起写（[0] 是 BCR），每组 {键, SLM}。
		unsigned int W = 1;
		for (unsigned int midI = 0; midI < N; midI++) {
			Element& E = GetEleOrder(Routes, midI);
			if (!ElementOrderSetTest(E, ElementOrderSet) ||
				GetEleOrderSize(E) < 2) {
				continue;
			}
			if (NullElementSetTest(GetEleOrder(E, 0), NullElementSet) ||
				GetEleOrder(E, 0).KeySpace == nullptr ||
				NullElementSetTest(GetEleOrder(E, 1), NullElementSet) ||
				GetEleOrder(E, 1).KeySpace == nullptr) continue;
			// Deep-copy into Range: '|=' only aliases the DbgRoutes checkout
			// buffers - they are freed when the leaf checkout is relieved, so
			// the build node would hold dangling name/SLM pointers and AV
			// on ElementEqual (BootstrapBuildKeyedSolution +compare).
			if (!SvcRouteDeepCopyGuarded(GetEleOrder(E, 0), GetEleOrder(Range, W)))
				GetEleOrder(Range, W) |= GetEleOrder(E, 0);
			if (!SvcRouteDeepCopyGuarded(GetEleOrder(E, 1), GetEleOrder(Range, W + 1)))
				GetEleOrder(Range, W + 1) |= GetEleOrder(E, 1);
			W += 2;
		}
		// 空 BKDom 在框架里物理上等于 null 元素（KeySpace=null）：此时
		// 下游 BK 会把 BCR 当 BKDom 位置读，形状必须始终是一个合法序。
		if (SvcRouteDiagOn()) {
			fprintf(stderr, "[BKW2] n=%u valid=%u:", (unsigned)GetEleOrderSize(Range), Valid);
			for (unsigned int bi = 0; bi < GetEleOrderSize(Range) && bi < 6; bi++) {
				Element& BE = GetEleOrder(Range, bi);
				fprintf(stderr, " [%u sz=%u ", bi, (unsigned)BE.Size);
				if (BE.KeySpace != nullptr) {
					for (unsigned int kc = 0; kc < BE.Size && kc < 20; kc++) {
						unsigned char ch = (unsigned char)BE.KeySpace[kc];
						fputc((ch >= 32 && ch < 127) ? (int)ch : (int)'?', stderr);
					}
				}
				fputc(']', stderr);
			}
			fputc(10, stderr); fflush(stderr);
		}
		// Engine 与 ACM 是 0xFF00 语境中的会话期单例（QuestionFlowMap 与 EES 本体）；
		// 若在此对 Engine/ACM 做 DeepCopyElementFunction，会把整个 QuestionFlowMap
		// 深拷贝成游离副本，导致下游 BootstrapBuildKeyedSolution 把新节点建在副本上
		// 而真实引擎流图毫无变化，且 PMapSet/Map 函数指针表按 16 字节对齐会被误拆。
		// 此处直接传递 Engine 浅视图，并为 ACM 构造绑定真实 QuestionFlowMap 的 1 槽描述符。
		{
			Element& AcmSlot = GetEleOrder(Range, 2 + Valid * 2);
			Element& LiveEng = GetEleOrder(Domain, 2);
			if (ElementOrderSetTest(LiveEng, ElementOrderSet) &&
				LiveEng.KeySpace != nullptr &&
				GetEleOrderSize(LiveEng) > KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap &&
				GetEleOrder(LiveEng, KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap).KeySpace != nullptr) {
				Element AU;
				NewUIntElementFunction(EmptyElement, AU);
				GetUIntElement(AU) = 1;
				UIntNewElementOrderFunction(AU, AcmSlot);
				ReleaseElementFunction(EmptyElement, AU);
				GetEleOrder(AcmSlot, 0) |=
					GetEleOrder(LiveEng, KRSPollingDrivenZero_Struct::KRSPDZ_QuestionMap);
			}
			else {
				AcmSlot |= GetEleOrder(Domain, 3);
			}
		}
		{
			Element& EngSlot = GetEleOrder(Range, 1 + Valid * 2);
			EngSlot |= GetEleOrder(Domain, 2);
		}
		if (SvcRouteDiagOn()) {
			fprintf(stderr, "[RTD] out1 bcr=%u n=%u(nk=%u) eng=%u%c",
				(unsigned)GetEleOrder(Range, 0).Size,
				(unsigned)Range.Size,
				ElementOrderSetTest(Range, ElementOrderSet) ?
					(unsigned)GetEleOrderSize(Range) : 0u,
				(unsigned)GetEleOrder(Range, 1 + Valid * 2).Size, 10);
			fflush(stderr);
		}
		return true;
	}

}
extern "C" {
	__declspec(dllexport) Q_A::Map ServicePack(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServicePackFunction);
	__declspec(dllexport) Q_A::Map ServiceEncode(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceEncodeFunction);
	__declspec(dllexport) Q_A::Map ServiceDecode(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceDecodeFunction);
	__declspec(dllexport) Q_A::Map ServiceRequestNext(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceRequestNextFunction);
	__declspec(dllexport) Q_A::Map ServiceRespond(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceRespondFunction);
	__declspec(dllexport) Q_A::Map ServiceField(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceFieldFunction);
	__declspec(dllexport) Q_A::Map ServiceOrderItem(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceOrderItemFunction);
	__declspec(dllexport) Q_A::Map ServiceOrderItemKeep(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceOrderItemKeepFunction);
	__declspec(dllexport) Q_A::Map ServiceFieldEq(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceFieldEqFunction);
	__declspec(dllexport) Q_A::Map ServiceResponseMake(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceResponseMakeFunction);
	__declspec(dllexport) Q_A::Map ServiceOr(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceOrFunction);
	__declspec(dllexport) Q_A::Map ServiceNot(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceNotFunction);
	__declspec(dllexport) Q_A::Map ServiceAnd(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceAndFunction);
	__declspec(dllexport) Q_A::Map ServiceKBaseList(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceKBaseListFunction);
	__declspec(dllexport) Q_A::Map ServiceKBaseObjects(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceKBaseObjectsFunction);
		__declspec(dllexport) Q_A::Map ServiceKBaseObject(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceKBaseObjectFunction);
__declspec(dllexport) Q_A::Map ServiceInspectContexts(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectContextsFunction);
	__declspec(dllexport) Q_A::Map ServiceInspectQFlow(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectQFlowFunction);
	__declspec(dllexport) Q_A::Map ServiceInspectQFlowGuarded(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectQFlowGuardedFunction);
	__declspec(dllexport) Q_A::Map ServiceInspectMachine(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectMachineFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteLoad(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceRouteLoadFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteFilter(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceRouteFilterFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteMatch(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceRouteMatchFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteDomain(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceRouteDomainFunction);
	__declspec(dllexport) Q_A::Map ServiceGateBusy(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceGateBusyFunction);
	__declspec(dllexport) Q_A::Map ServiceGateMark(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceGateMarkFunction);
}



namespace Q_A {
// ===== form service channel (Form_KRS carrier, on Service_Exchange+TLV) =====
	constexpr unsigned int FileMagicForm = 0x5146524D;
	constexpr unsigned int FileMagicReceipt = 0x51435250;

	std::vector<std::string> ListFormDirPaths(const std::string& Dir,
		const char* Ext)
	{
		std::vector<std::pair<unsigned int, std::string>> Found;
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA((Dir + "\\*" + Ext).c_str(), &FD);
		if (H == INVALID_HANDLE_VALUE) return {};
		do {
			if (FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			unsigned int Seq = 0;
			const char* P = FD.cFileName;
			if (*P < '0' || *P > '9') continue;
			while (*P >= '0' && *P <= '9') { Seq = Seq * 10 + (unsigned int)(*P - '0'); P++; }
			Found.push_back({ Seq, FD.cFileName });
		} while (FindNextFileA(H, &FD));
		FindClose(H);
		std::sort(Found.begin(), Found.end(),
			[](const std::pair<unsigned int, std::string>& A,
				const std::pair<unsigned int, std::string>& B) { return A.first < B.first; });
		std::vector<std::string> Out;
		for (auto& F : Found) Out.push_back(Dir + "\\" + F.second);
		return Out;
	}

	bool ServiceFormSubmitFunction(Element& Domain, Element& Range)
	{
		if (SvcRouteDiagOn()) { fprintf(stderr, "[MAP] FormSubmit enter\n"); fflush(stderr); }
		std::string Dir = StreamToString(GetEleOrder(Domain, 0));
		if (Dir.empty()) Dir = "..\\..\\KRS\\Service_Exchange";
		CreateDirectoryA(Dir.c_str(), nullptr);
		std::string FDir = Dir + "\\forms";
		CreateDirectoryA(FDir.c_str(), nullptr);
		CreateDirectoryA((Dir + "\\receipts").c_str(), nullptr);

		unsigned int Seq = 1;
		std::vector<unsigned int> FormSeqs, RcptSeqs;
		for (int T = 0; T < 2; T++) {
			std::string SD = T == 0 ? FDir : (Dir + "\\receipts");
			for (const std::string& P : ListFormDirPaths(SD,
				T == 0 ? ".form" : ".rcpt")) {
				unsigned int V = 0;
				const char* B = P.c_str() + P.find_last_of("\\/") + 1;
				while (*B >= '0' && *B <= '9') { V = V * 10 + (unsigned int)(*B - '0'); B++; }
				(T == 0 ? FormSeqs : RcptSeqs).push_back(V);
				if (V >= Seq) Seq = V + 1;
			}
		}
		// 同名未回执表单复用：调试循环可能把同一任务键捕获多次，
		// 每次都会走到这里——同一标题的表单若还没有回执，直接复用其 seq，
		// 避免前端堆出多个同样的输入框（各链仍各自等回执，非阻塞重试）。
		{
			std::string Title;
			try {
				if (PackageType(GetEleOrder(Domain, 1)) == TagOrder &&
					PackageOrderSize(GetEleOrder(Domain, 1)) >= 1) {
					Element& T0 = GetEleOrder(PackageContent(GetEleOrder(Domain, 1)), 0);
					if (PackageType(T0) == TagStream && PackageContent(T0).Size > 0) {
						Title.assign(PackageContent(T0).KeySpace,
							PackageContent(T0).Size);
						while (!Title.empty() && Title.back() == 0) Title.pop_back();
					}
				}
			}
			catch (...) { Title.clear(); }
			if (!Title.empty()) {
				for (unsigned int FS : FormSeqs) {
					bool Answered = false;
					for (unsigned int RS : RcptSeqs) if (RS == FS) { Answered = true; break; }
					if (!Answered) {
						std::string DP = Dir + "\\receipts\\" +
							std::to_string(FS) + ".rcpt.done";
						if (GetFileAttributesA(DP.c_str()) != INVALID_FILE_ATTRIBUTES)
							Answered = true;
					}
					std::string FP = FDir + "\\" + std::to_string(FS) + ".form";
					std::string Data;
					if (!ReadWholeFile(FP, Data) || Data.size() < 8) continue;
					// 已答且刚答完（3s 内）：同一次投递被重复捕获出的链，
					// 复用该 seq 重放已答值，避免回执一答完就新建下一个输入表单。
					if (Answered) {
						std::string DP = Dir + "\\receipts\\" +
							std::to_string(FS) + ".rcpt.done";
						WIN32_FILE_ATTRIBUTE_DATA FA;
						if (GetFileAttributesExA(DP.c_str(), GetFileExInfoStandard, &FA)) {
							FILETIME Now;
							GetSystemTimeAsFileTime(&Now);
							ULARGE_INTEGER A, N;
							A.LowPart = FA.ftLastWriteTime.dwLowDateTime;
							A.HighPart = FA.ftLastWriteTime.dwHighDateTime;
							N.LowPart = Now.dwLowDateTime;
							N.HighPart = Now.dwHighDateTime;
							unsigned long long Delta100ns = N.QuadPart - A.QuadPart;
							if (Delta100ns < 30000000ull) {  // 3 秒
								if (Data.find(Title) == std::string::npos) continue;
								if (NullElementSetTest(Range, NullElementSet)) {
									NewUIntElementFunction(EmptyElement, Range);
								}
								GetUIntElement(Range) = FS;
								if (SvcRouteDiagOn()) {
									fprintf(stderr, "[MAP] FormSubmit replay seq=%u\n", FS);
									fflush(stderr);
								}
								return true;
							}
						}
						continue;
					}
					if (Data.size() < 12) continue;
					// 标题字节在帧内出现即视为同表单（标题为短 ASCII/UTF-8 串）
					if (Data.find(Title) == std::string::npos) continue;
					if (NullElementSetTest(Range, NullElementSet)) {
						NewUIntElementFunction(EmptyElement, Range);
					}
					GetUIntElement(Range) = FS;
					if (SvcRouteDiagOn()) {
						fprintf(stderr, "[MAP] FormSubmit reuse seq=%u\n", FS);
						fflush(stderr);
					}
					return true;
				}
			}
		}
		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = Seq;

		Element Out;
		CopyElementFunction(GetEleOrder(Domain, 1), Out);
		if (SvcRouteDiagOn()) {
			unsigned int PT = PackageType(Out);
			fprintf(stderr, "[MAP] FormPkg type=%u sz=%u\n", PT, Out.Size);
			if (PT == TagOrder) {
				Element& C = PackageContent(Out);
				unsigned int N = C.KeySpace ? GetEleOrderSize(C) : 0;
				fprintf(stderr, "[MAP] FormPkg n=%u\n", N);
				for (unsigned int I = 0; I < N && I < 6; I++) {
					Element& CH = GetEleOrder(C, I);
					fprintf(stderr, "[MAP] FormPkg[%u] sz=%u ks=%d tag=%u\n", I, CH.Size, CH.KeySpace != nullptr, PackageType(CH));
					if (CH.KeySpace != nullptr && CH.Size >= 2 * sizeof(Element)) {
						Element& C0 = GetEleOrder(CH, 0);
						Element& C1 = GetEleOrder(CH, 1);
						fprintf(stderr, "[MAP]   ch0 sz=%u ch1 sz=%u\n", C0.Size, C1.Size);
						if (C0.KeySpace != nullptr && C0.Size > 0 && C0.Size < 64) {
							fprintf(stderr, "[MAP]   ch0bytes=");
							for (unsigned int B = 0; B < C0.Size; B++)
								fprintf(stderr, "%02X", (unsigned char)C0.KeySpace[B]);
							fprintf(stderr, "\n");
						}
					}
				}
			}
			fflush(stderr);
		}

		if (PackageType(Out) == TagOrder && PackageOrderSize(Out) >= 1) {
			Element& S0 = GetEleOrder(PackageContent(Out), 0);
			if (PackageType(S0) == TagUInt &&
				PackageContent(S0).Size == sizeof(unsigned int)) {
				GetUIntElement(PackageContent(S0)) = Seq;
			}
		}

		std::string Bytes;
		unsigned int V = FileMagicForm;
		Bytes.append((char*)&V, (char*)&V + 4);
		V = FileVersion;
		Bytes.append((char*)&V, (char*)&V + 4);
		EncodeInto(Out, Bytes);
		ReleaseElementFunction(EmptyElement, Out);
		std::string Target = FDir + "\\" + std::to_string(Seq) + ".form";
		std::string Tmp = Target + ".tmp";
		if (SvcRouteDiagOn()) {
			char Cwd[MAX_PATH] = { 0 };
			GetCurrentDirectoryA(MAX_PATH, Cwd);
			fprintf(stderr, "[MAP] FormSubmit dir=%s target=%s cwd=%s%c",
				Dir.c_str(), Target.c_str(), Cwd, 10);
			fflush(stderr);
		}
		// 常开指纹：写失败原实现静默 return，前端只看到"没弹窗"而无法归因。
		if (!WriteWholeFile(Tmp, Bytes)) {
			fprintf(stderr, "[MAP] FormSubmit write-fail tmp=%s err=%lu%c",
				Tmp.c_str(), (unsigned long)GetLastError(), 10);
			fflush(stderr);
			return true;
		}
		if (!MoveFileExA(Tmp.c_str(), Target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
			fprintf(stderr, "[MAP] FormSubmit move-fail dst=%s err=%lu%c",
				Target.c_str(), (unsigned long)GetLastError(), 10);
			fflush(stderr);
		}
		else {
			fprintf(stderr, "[MAP] FormSubmit wrote seq=%u bytes=%u%c",
				Seq, (unsigned int)Bytes.size(), 10);
			fflush(stderr);
		}
		return true;
	}

	extern bool SvcSandboxWaitYield();
	bool ServiceFormReceiptFunction(Element& Domain, Element& Range)
	{
		if (SvcRouteDiagOn()) { fprintf(stderr, "[MAP] FormReceipt enter\n"); fflush(stderr); }
		std::string Dir = StreamToString(GetEleOrder(Domain, 0));
		if (Dir.empty()) Dir = "..\\..\\KRS\\Service_Exchange";
		unsigned int TimeoutMs = GetEleOrder(Domain, 1).Size == sizeof(unsigned int) ?
			GetUIntElement(GetEleOrder(Domain, 1)) : 0;
		// 可选 Domain[2] = 表单 seq：只消费同 seq 的回执，其它表单的回执
		// 原样留在 receipts/ 目录（多表单/乱序提交时不会互相吞）。
		unsigned int WantSeq = UINT_MAX;
		if (GetEleOrderSize(Domain) > 2 &&
			GetEleOrder(Domain, 2).Size == sizeof(unsigned int)) {
			WantSeq = GetUIntElement(GetEleOrder(Domain, 2));
		}
		CreateDirectoryA(Dir.c_str(), nullptr);
		std::string RDir = Dir + "\\receipts";
		CreateDirectoryA(RDir.c_str(), nullptr);
		CreateDirectoryA((Dir + "\\forms").c_str(), nullptr);

		Element U;
		MakeUInt(3, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		MakeBool(false, GetEleOrder(Range, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, 2));

		unsigned long long Deadline = GetTickCount64() + TimeoutMs;
		for (;;) {
			for (const std::string& Path : ListFormDirPaths(RDir, ".rcpt")) {
				std::string Data;
				if (!ReadWholeFile(Path, Data)) continue;
				Element Package;
				ZeroElementFunction(EmptyElement, Package);
				DecodeCursor C{ Data.data(), Data.data() + Data.size() };
				unsigned int VV = 0;
				bool Ok = ReadU32(C, VV) && VV == FileMagicReceipt &&
					ReadU32(C, VV) && VV == FileVersion &&
					DecodeInto(C, Package);
				if (!Ok) {
					MoveFileExA(Path.c_str(), (Path + ".bad").c_str(),
						MOVEFILE_REPLACE_EXISTING);
					continue;
				}
				if (WantSeq != UINT_MAX) {
					unsigned int GotSeq = UINT_MAX;
					try {
						if (ElementOrderSetTest(Package, ElementOrderSet) &&
							GetEleOrderSize(Package) > 0 &&
							GetEleOrder(Package, 0).Size == sizeof(unsigned int)) {
							GotSeq = GetUIntElement(GetEleOrder(Package, 0));
						}
					}
					catch (...) { GotSeq = UINT_MAX; }
					if (GotSeq != WantSeq) {
						ZeroElementFunction(EmptyElement, Package);
						continue;
					}
				}
				// 消费即改名 .rcpt.done：同 seq 的重复链可重放同一回执
				// （重复捕获出的多链因此得到一致结果，而不是各自空算）。
				MoveFileExA(Path.c_str(), (Path + ".done").c_str(),
					MOVEFILE_REPLACE_EXISTING);
				GetBoolElement(GetEleOrder(Range, 0)) = true;
				GetEleOrder(Range, 1) &= Package;
				std::string PathCopy = Path;
				MakeBytes(PathCopy.c_str(), (unsigned int)PathCopy.size() + 1,
					GetEleOrder(Range, 2));
				return true;
			}
			// 该表单已被别的链消费：重放 <seq>.rcpt.done 的内容，
			// 让重复捕获出的同 seq 链得到一致结果（幂等），不再空等或空算。
			if (WantSeq != UINT_MAX) {
				std::string DonePath = RDir + "\\" +
					std::to_string(WantSeq) + ".rcpt.done";
				std::string DData;
				if (ReadWholeFile(DonePath, DData) && DData.size() > 8) {
					Element DPkg;
					ZeroElementFunction(EmptyElement, DPkg);
					DecodeCursor DC{ DData.data(), DData.data() + DData.size() };
					unsigned int DV = 0;
					bool DOk = ReadU32(DC, DV) && DV == FileMagicReceipt &&
						ReadU32(DC, DV) && DV == FileVersion &&
						DecodeInto(DC, DPkg);
					if (DOk) {
						GetBoolElement(GetEleOrder(Range, 0)) = true;
						GetEleOrder(Range, 1) &= DPkg;
						MakeBytes(DonePath.c_str(),
							(unsigned int)DonePath.size() + 1,
							GetEleOrder(Range, 2));
						return true;
					}
					ZeroElementFunction(EmptyElement, DPkg);
				}
			}
			if (TimeoutMs == 0 || GetTickCount64() >= Deadline) return true;
			// 沙盒步进让位：等待间隙释放 QFM 锁让其它 op/相位进入；
			// 引擎拆解/退出请求时提前返回（不再烧满超时）。非沙盒线程为纯 Sleep。
			if (SvcSandboxWaitYield()) return true;
		}
	}

	// 数值 -> 十进制字符串。表单字段的 val 必须是流元素，而方案算出来的
	// 都是 UInt，没有这一步就只能靠 .pi 里写死字面量。
	bool ServiceUIntStrFunction(Element& Domain, Element& Range)
	{
		// Always-on: this is the first node of every form chain, so "did it
		// run at all" decides whether the stall is in dispatch or in settle.
		{
			static unsigned int s_UStr = 0;
			if (s_UStr < 12) {
				s_UStr++;
				Element& D0 = GetEleOrder(Domain, 0);
				fprintf(stderr, "[USTR] dn=%u d0ks=%d d0sz=%u%c",
					GetEleOrderSize(Domain), (int)(D0.KeySpace != nullptr),
					(unsigned int)D0.Size, 10);
				fflush(stderr);
			}
		}
		char Buf[32];
		unsigned int V = 0;
		Element& D0 = GetEleOrder(Domain, 0);
		try { V = GetUIntElement(D0); } catch (...) { V = 0; }
		int N = snprintf(Buf, sizeof(Buf), "%u", V);
		if (N < 0) N = 0;
		MakeBytes(Buf, (unsigned int)N, Range);
		return true;
	}

	// 字段序：把若干「单个字段包」串成一个可分页的序。
	// 表单契约 body[1] = Order[N]{ field }，N 个字段要拼成一个序，
	// 而脚本只有二元 PutPair，所以由原语做这段机械拼接。
	// Domain = Order[N]{ field(可空) }，Range = Order[M]{ field }（跳过空槽）。
	bool ServiceFieldSeqFunction(Element& Domain, Element& Range)
	{
		unsigned int N = ElementOrderSetTest(Domain, ElementOrderSet) ?
			GetEleOrderSize(Domain) : 0;
		unsigned int K = 0;
		for (unsigned int I = 0; I < N; I++)
			if (!NullElementSetTest(GetEleOrder(Domain, I), NullElementSet)) K++;
		Element U;
		MakeUInt(K, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		unsigned int W = 0;
		for (unsigned int I = 0; I < N; I++) {
			Element& S = GetEleOrder(Domain, I);
			if (NullElementSetTest(S, NullElementSet)) continue;
			CopyElementFunction(S, GetEleOrder(Range, W++));
		}
		return true;
	}

	Map ServiceFormSubmit(&ElementOrderSet, &ElementOrderSet,
		ServiceFormSubmitFunction);
	Map ServiceFormReceipt(&ElementOrderSet, &ElementOrderSet,
		ServiceFormReceiptFunction);
	Map ServiceUIntStr(&ElementOrderSet, &NullElementSet,
		ServiceUIntStrFunction);
	Map ServiceFieldSeq(&ElementOrderSet, &NullElementSet,
		ServiceFieldSeqFunction);

}


