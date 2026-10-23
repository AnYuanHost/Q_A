#include"Service.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

#include<Windows.h>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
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
			unsigned int Seq = UINT_MAX;
			std::string Path = PickOldestRequest(ReqDir, Seq);
			while (!Path.empty()) {
				Element Package;
				ZeroElementFunction(EmptyElement, Package);
				if (ClaimRequestFile(Path, Package)) {
					GetBoolElement(GetEleOrder(Range, 0)) = true;
					GetEleOrder(Range, 1) &= Package;
					std::string PathCopy = Path;
					MakeBytes(PathCopy.c_str(), (unsigned int)PathCopy.size() + 1,
						GetEleOrder(Range, 2));
					return true;
				}
				ReleaseElementFunction(EmptyElement, Package);
				Path = PickOldestRequest(ReqDir, Seq);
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
			return true;
		}
		GetBoolElement(Range) =
			MoveFileExA(Tmp.c_str(), Target.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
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
}


