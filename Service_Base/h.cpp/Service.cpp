#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"ServiceObjectIO.h"
#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<string>
#include<vector>
#include<algorithm>
#include<atomic>
#include<map>

namespace Q_A {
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
			if (Match == Deny) {
				ZeroElementFunction(EmptyElement, Package);	// 解码结果丢弃，文件保留
				return false;
			}
		}
		DeleteFileA(Path.c_str());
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
			Sleep(50);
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
		ReleaseElementFunction(EmptyElement, Root);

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
						if (SI == 0) continue;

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
									Element& MatRef = GetEleOrder(Pr, 1);
									if (SuperIndexSetTest(MatRef, SuperIndexSet) && MatRef.Size > 0) {
										SuperIndexToUIntFunction(MatRef, UIntE);
										if (GetUIntElement(UIntE) != 0) Refs.push_back(GetUIntElement(UIntE));
									}
								}
							}
							Element Idx, ShowSI;
							NewUIntElementFunction(EmptyElement, Idx);
							// ShowStream quality = object segment base + ShowStream
							// (kernel 0x10000, service 0x80000, ...).
							GetUIntElement(UIntE) = (SI & 0xFFFF0000u) +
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
				if (QS.KeySpace == nullptr || QS.Size != 3) {	// SuperIndex 恒 3 字节（SetTest 恒真不可用）
					continue;
				}
				SuperIndexToUIntFunction(QS, UIntElement);
				unsigned int Q = GetUIntElement(UIntElement);
				Element& Mat = GetEleOrder(Pr, 1);

				if (Q == (ObjUInt & 0xFFFF0000u) + IntentionalitySuperIndex::ShowStream &&
					Mat.KeySpace != nullptr && Mat.Size > 0) {
					Name = TextToUtf8(Mat.KeySpace, Mat.Size);
				}

				Element QP, MP, It;
				SvcUIntPkg(Q, QP);
				Element TU;
				NewUIntElementFunction(EmptyElement, TU);
				bool MatIsSI = Mat.KeySpace != nullptr && Mat.Size == 3 &&
					SuperIndexToUIntFunction(Mat, TU);
				if (MatIsSI) {
					Element TP, VP;
					SvcStrPkgN("si", TP);
					SvcUIntPkg(GetUIntElement(TU), VP);
					SvcObjPkg({ {"t",&TP},{"v",&VP} }, MP);
					ReleaseElementFunction(EmptyElement, TU);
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
				ReleaseElementFunction(EmptyElement, TU);
				SvcObjPkg({ {"q",&QP},{"m",&MP} }, It);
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
								ReleaseElementFunction(EmptyElement, NP);
								ReleaseElementFunction(EmptyElement, TP);
								ReleaseElementFunction(EmptyElement, VP);
								ReleaseElementFunction(EmptyElement, CP);
								ReleaseElementFunction(EmptyElement, FP);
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
				ReleaseElementFunction(EmptyElement, SiP);
				ReleaseElementFunction(EmptyElement, NmP);
				ReleaseElementFunction(EmptyElement, TpP);
				ReleaseElementFunction(EmptyElement, ObP);
				ReleaseElementFunction(EmptyElement, ObP2);
				ReleaseElementFunction(EmptyElement, SzP);
				ReleaseElementFunction(EmptyElement, SyP);
				ReleaseElementFunction(EmptyElement, PaP);
				for (auto& E : PStore) ReleaseElementFunction(EmptyElement, E);
			}
		}

		std::vector<Element*> Items;
		for (auto& E : Store) Items.push_back(&E);
		SvcArrPkg(Items, Range);
		for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	// Domain = {KRSPDZ 元素}：扫描引擎的问答流图，输出
	// {nodes:[{id,label,state}], edges:[{from,to}], counts:[{state,count}]}。
	bool ServiceInspectQFlowFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		using namespace QuestionFlowMap_Struct;
		using namespace KRSPollingDrivenZero_Struct;

		Element& Engine = GetEleOrder(Domain, 0);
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
			Element IdP, LbP, StP, StxP, AdP, N;
			SvcStrPkgN(Id, IdP);
			SvcStrPkgN(GbkToUtf8(Label.data(), (unsigned int)Label.size()), LbP);
			SvcStrPkg(StateName[State], (unsigned int)strlen(StateName[State]), StP);
			SvcStrPkgN(StateText[State], StxP);
			SvcUIntPkg(A, AdP);
			SvcObjPkg({ {"id",&IdP},{"label",&LbP},{"state",&StP},
				{"stateText",&StxP},{"addr",&AdP} }, N);
			NStore.push_back(N);
			ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, LbP);
			ReleaseElementFunction(EmptyElement, StP);
			ReleaseElementFunction(EmptyElement, StxP);
			ReleaseElementFunction(EmptyElement, AdP);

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
		SvcObjPkg({ {"name",&NmP},{"role",&RlP},{"state",&StP},
			{"round",&RdP},{"exit",&ExP},{"inFlight",&IfP},{"driven",&DvP},
			{"poolEnd",&PEP},{"poolEmpty",&PMP},{"poolPage",&PGP},
			{"poolLive",&PLP},{"units",&UnP} }, M);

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


	// 档案 SI 段 → 库文件夹（直读通道，同 Prepare 侧 LoadPlanSLM 约定）。
	inline const char* SvcRouteLibFolder(unsigned int ArchiveSI)
	{
		switch (ArchiveSI & 0xFFFF0000) {
		case 0x20000: return "..\\..\\KRS\\Bootstrap_KRS\\";
		case 0x70000: return "..\\..\\KRS\\Constant_KRS\\";
		case 0x90000: return "..\\..\\KRS\\Context_KRS\\";
		case 0xA0000: return "..\\..\\KRS\\Workshop_KRS\\";
		case 0xB0000: return "..\\..\\KRS\\Assist_KRS\\";
		case 0x250000: return "..\\..\\KRS\\Filter_KRS\\";
		}
		// static-table miss: user-lib segment -> folder via the mount-time
		// folder dictionaries ([offset,+0xFFFF] -> folder, same source as SvcWsLibInfo).
		static thread_local std::string DynFolder;
		DynFolder.clear();
		{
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

	bool ServiceRouteEntriesRead(std::vector<ServiceRouteEntry>& Out)
	{
		Element Obj;
		if (!SvcObjIO::ReadObjectFile("..\\..\\KRS\\Service_KRS\\524335.txt",
			Obj) &&
			!SvcObjIO::ReadMergedObjectRecord("..\\..\\KRS\\Service_KRS\\merged.txt",
				ServiceIntentionalitySuperIndex::ISIOffset +
					47,
				Obj)) {
			return false;
		}
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		bool Found = SvcObjIO::ObjectReadSlot(Obj,
			ServiceIntentionalitySuperIndex::ISIOffset +
				ServiceIntentionalitySuperIndex::CannedData, Mat);
		if (!Found || Mat.KeySpace == nullptr ||
			Mat.Size < sizeof(unsigned int)) {
			ZeroElementFunction(EmptyElement, Mat);
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			return false;
		}
		char* Cur = Mat.KeySpace;
		char* End = Mat.KeySpace + Mat.Size;
		unsigned int N = *(unsigned int*)Cur; Cur += 4;
		for (unsigned int midI = 0; midI < N && Cur < End; midI++) {
			if (Cur + 4 > End) break;
			unsigned int NL = *(unsigned int*)Cur; Cur += 4;
			if (Cur + NL + 8 > End) break;
			ServiceRouteEntry E;
			E.Op.assign(Cur, NL);
			while (!E.Op.empty() && E.Op.back() == '\0') E.Op.pop_back();
			Cur += NL;
			E.ArchiveSI = *(unsigned int*)Cur; Cur += 4;
			E.Flags = *(unsigned int*)Cur; Cur += 4;
			Out.push_back(E);
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return true;
	}

	// 物化路由条目 SLM：档案直读（段→文件夹），读不到即弃条。
	static bool SvcRouteLoadSLM(unsigned int ArchiveSI, Element& SLM)
	{
		try {
			if (SolutionArchiveReadFromFolder(
				SvcRouteLibFolder(ArchiveSI), ArchiveSI & 0xFFFF0000,
				ArchiveSI, SLM)) {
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
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(0x80000 + 40, SLM)) {
				SvcRouteAppend(Range, "ServiceLoop", SLM, SvcRouteFlagInfra);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}
		std::vector<ServiceRouteEntry> Entries;
		ServiceRouteEntriesRead(Entries);
		for (auto& E : Entries) {
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(E.ArchiveSI, SLM)) {
				SvcRouteAppend(Range, E.Op.c_str(), SLM, E.Flags);
				fprintf(stderr, "[SvcRoute] %s si=%u loaded\n", E.Op.c_str(), E.ArchiveSI);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				fprintf(stderr, "[SvcRoute] %s si=%u LOAD-FAILED folder=%s\n",
					E.Op.c_str(), E.ArchiveSI, SvcRouteLibFolder(E.ArchiveSI));
			}
			fflush(stderr);
		}
		// 末项固定 ServiceDefault（未知 op 兜底）。
		{
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(0x80000 + 43, SLM)) {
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

	bool ServiceRouteDomainFunction(Element& Domain, Element& Range)
	{
		Element& Routes = GetEleOrder(Domain, 1);
		unsigned int N = ElementOrderSetTest(Routes, ElementOrderSet) ?
			GetEleOrderSize(Routes) : 0;
		Element U;
		MakeUInt(1 + N * 2 + 2, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Range, 0) |= GetEleOrder(Domain, 0);
		for (unsigned int midI = 0; midI < N; midI++) {
			Element& E = GetEleOrder(Routes, midI);
			if (!ElementOrderSetTest(E, ElementOrderSet) ||
				GetEleOrderSize(E) < 2) {
				continue;
			}
			GetEleOrder(Range, 1 + midI * 2) |= GetEleOrder(E, 0);
			GetEleOrder(Range, 2 + midI * 2) |= GetEleOrder(E, 1);
		}
		GetEleOrder(Range, 1 + N * 2) |= GetEleOrder(Domain, 2);
		GetEleOrder(Range, 2 + N * 2) |= GetEleOrder(Domain, 3);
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


