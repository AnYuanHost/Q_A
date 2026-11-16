#include"ImGuiWidget.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"

#include<cstring>
#include<cstdio>
#include<string>

namespace Q_A {

	using namespace ImGuiWidgetIntentionalitySuperIndex;

	// ======================================================================
	// WidgetCmdEncoder
	// ======================================================================
	WidgetCmdEncoder::WidgetCmdEncoder()
		: Buffer_(nullptr), Capacity_(0), Offset_(0), CmdCount_(0),
		  ParamCountPos_(0), ParamCount_(0)
	{
		Grow(256);
		// 前导 u32 指令数占位（NextCmd 每次同步写头）
		unsigned int Zero = 0;
		AppendRaw(&Zero, sizeof(unsigned int));
		ParamCountPos_ = 0;
		ParamCount_ = 0;
	}

	WidgetCmdEncoder::~WidgetCmdEncoder()
	{
		if (Buffer_ != nullptr) {
			delete[] Buffer_;
			Buffer_ = nullptr;
		}
	}

	void WidgetCmdEncoder::Grow(unsigned int Need)
	{
		unsigned int NewCap = (Capacity_ == 0) ? 256 : Capacity_;
		while (NewCap < Need) NewCap *= 2;
		if (NewCap == Capacity_) return;
		unsigned char* NewBuf = new unsigned char[NewCap];
		if (Buffer_ != nullptr) {
			memcpy_s(NewBuf, NewCap, Buffer_, Offset_);
			delete[] Buffer_;
		}
		Buffer_ = NewBuf;
		Capacity_ = NewCap;
	}

	void WidgetCmdEncoder::AppendRaw(const void* Src, unsigned int Len)
	{
		Grow(Offset_ + Len);
		if (Len != 0 && Src != nullptr) {
			memcpy_s(Buffer_ + Offset_, Capacity_ - Offset_, Src, Len);
		}
		Offset_ += Len;
	}

	void WidgetCmdEncoder::FlushParams()
	{
		// 把「当前这条」指令的参数个数回填到它的占位处。
		// 必须在 NextCmd 与取结果（Data/Size/CmdCount）之前调用，
		// 否则最后一条指令的参数个数永远是 0。
		if (ParamCountPos_ != 0 && Buffer_ != nullptr) {
			memcpy_s(Buffer_ + ParamCountPos_, sizeof(unsigned int),
				&ParamCount_, sizeof(unsigned int));
		}
	}

	void WidgetCmdEncoder::NextCmd(unsigned int CmdCode)
	{
		FlushParams();
		AppendRaw(&CmdCode, sizeof(unsigned int));
		ParamCountPos_ = Offset_;					// 参数个数占位
		AppendRaw(&ParamCount_, sizeof(unsigned int));
		ParamCount_ = 0;
		CmdCount_++;
		// 同步写头
		memcpy_s(Buffer_, sizeof(unsigned int), &CmdCount_, sizeof(unsigned int));
	}

	void WidgetCmdEncoder::AddUInt(unsigned int Value)
	{
		unsigned int T = ParamUInt, L = sizeof(unsigned int);
		AppendRaw(&T, sizeof(T)); AppendRaw(&L, sizeof(L));
		AppendRaw(&Value, sizeof(Value));
		ParamCount_++;
	}

	void WidgetCmdEncoder::AddInt(int Value)
	{
		unsigned int T = ParamInt, L = sizeof(int);
		AppendRaw(&T, sizeof(T)); AppendRaw(&L, sizeof(L));
		AppendRaw(&Value, sizeof(Value));
		ParamCount_++;
	}

	void WidgetCmdEncoder::AddDouble(double Value)
	{
		unsigned int T = ParamDouble, L = sizeof(double);
		AppendRaw(&T, sizeof(T)); AppendRaw(&L, sizeof(L));
		AppendRaw(&Value, sizeof(Value));
		ParamCount_++;
	}

	void WidgetCmdEncoder::AddString(const char* Text)
	{
		unsigned int L = (Text != nullptr)
			? (unsigned int)strlen(Text) + 1 : 1;
		unsigned int T = ParamString;
		AppendRaw(&T, sizeof(T)); AppendRaw(&L, sizeof(L));
		if (Text != nullptr) AppendRaw(Text, L);
		else { char Z = 0; AppendRaw(&Z, 1); }
		ParamCount_++;
	}

	void WidgetCmdEncoder::AddBool(bool Value)
	{
		unsigned int T = ParamBool, L = sizeof(unsigned int);
		unsigned int V = Value ? 1u : 0u;
		AppendRaw(&T, sizeof(T)); AppendRaw(&L, sizeof(L));
		AppendRaw(&V, sizeof(V));
		ParamCount_++;
	}

	// ======================================================================
	// WidgetCmdDecoder
	// ======================================================================
	bool WidgetCmdDecoder::Parse(const unsigned char* Data, unsigned int Size)
	{
		Base_ = Data; Size_ = Size; CmdCount_ = 0;
		if (Data == nullptr || Size < sizeof(unsigned int)) return false;
		unsigned int N = 0;
		memcpy_s(&N, sizeof(N), Data, sizeof(N));
		if (N > 100000) return false;			// 明显非法（防越界扫）
		CmdCount_ = N;
		return true;
	}

	bool WidgetCmdDecoder::CmdAt(unsigned int Index, WidgetCmdItem& Out) const
	{
		if (Index >= CmdCount_ || Base_ == nullptr) return false;
		unsigned int Off = sizeof(unsigned int);
		for (unsigned int I = 0; I <= Index; I++) {
			if (Off + 4 > Size_) return false;
			unsigned int Code = 0;
			memcpy_s(&Code, sizeof(Code), Base_ + Off, 4);
			Off += 4;
			if (Off + 4 > Size_) return false;
			unsigned int PC = 0;
			memcpy_s(&PC, sizeof(PC), Base_ + Off, 4);
			Off += 4;
			if (I == Index) {
				Out.CmdCode = Code;
				Out.ParamCount = PC;
				Out.ParamBase = Base_ + Off;
				return true;
			}
			// 跳过本条指令的全部参数：每个参数 8 字节头 + 载荷
			for (unsigned int P = 0; P < PC; P++) {
				if (Off + 8 > Size_) return false;
				unsigned int L = 0;
				memcpy_s(&L, sizeof(L), Base_ + Off + 4, 4);
				Off += 8 + L;
				if (Off > Size_) return false;
			}
		}
		return false;
	}

	bool WidgetCmdDecoder::ParamAt(const WidgetCmdItem& Cmd, unsigned int ParamIndex,
		WidgetCmdParam& Out) const
	{
		if (ParamIndex >= Cmd.ParamCount || Cmd.ParamBase == nullptr) return false;
		const unsigned char* P = Cmd.ParamBase;
		unsigned int Remain = Size_ - (unsigned int)(P - Base_);
		for (unsigned int I = 0; I <= ParamIndex; I++) {
			if (Remain < 8) return false;
			unsigned int T = 0, L = 0;
			memcpy_s(&T, sizeof(T), P, 4);
			memcpy_s(&L, sizeof(L), P + 4, 4);
			if (8 + L > Remain) return false;
			if (I == ParamIndex) {
				Out.TypeCode = T;
				Out.Length = L;
				Out.Payload = P + 8;
				return true;
			}
			P += 8 + L;
			Remain -= 8 + L;
		}
		return false;
	}

	unsigned int WidgetCmdDecoder::AsUInt(const WidgetCmdParam& P, unsigned int Default) const
	{
		if (P.TypeCode != ParamUInt || P.Length != sizeof(unsigned int)) return Default;
		unsigned int V = 0;
		memcpy_s(&V, sizeof(V), P.Payload, sizeof(V));
		return V;
	}

	int WidgetCmdDecoder::AsInt(const WidgetCmdParam& P, int Default) const
	{
		if (P.TypeCode != ParamInt || P.Length != sizeof(int)) return Default;
		int V = 0;
		memcpy_s(&V, sizeof(V), P.Payload, sizeof(V));
		return V;
	}

	double WidgetCmdDecoder::AsDouble(const WidgetCmdParam& P, double Default) const
	{
		if (P.TypeCode != ParamDouble || P.Length != sizeof(double)) return Default;
		double V = 0;
		memcpy_s(&V, sizeof(V), P.Payload, sizeof(V));
		return V;
	}

	bool WidgetCmdDecoder::AsBool(const WidgetCmdParam& P, bool Default) const
	{
		if (P.TypeCode != ParamBool || P.Length != sizeof(unsigned int)) return Default;
		unsigned int V = 0;
		memcpy_s(&V, sizeof(V), P.Payload, sizeof(V));
		return V != 0;
	}

	const char* WidgetCmdDecoder::AsString(const WidgetCmdParam& P) const
	{
		if (P.TypeCode != ParamString || P.Length == 0) return "";
		return (const char*)P.Payload;
	}

	// ======================================================================
	// 原语 Map 实现
	// ======================================================================
	namespace ImGuiWidgetDetail {

		bool ImGuiWidgetVersionFunction(Element& Domain, Element& Range)
		{
			const char* Ver = "imgui-widget/0.3";
			unsigned int Len = (unsigned int)strlen(Ver) + 1;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Len;
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, Range.Size, Ver, Len);
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}

		// Domain = {控键码 UInt, 参数…}；Range = 字节流元素。
		bool WidgetEncodeCmdFunction(Element& Domain, Element& Range)
		{
			if (GetEleOrderSize(Domain) < 1) return false;
			Element& CodeE = GetEleOrder(Domain, 0);
			if (CodeE.KeySpace == nullptr || CodeE.Size != sizeof(unsigned int)) return false;

			WidgetCmdEncoder Enc;
			Enc.NextCmd(GetUIntElement(CodeE));

			unsigned int N = GetEleOrderSize(Domain);
			for (unsigned int I = 1; I < N; I++) {
				Element& P = GetEleOrder(Domain, I);
				if (P.KeySpace == nullptr || P.Size == 0) { Enc.AddUInt(0); continue; }
				// 按长度猜类型：4B 当 UInt/Int/Bool 统一按 UInt 存，
				// 8B 当 Double，其余当字符串流（含 NUL）。
				if (P.Size == sizeof(double)) {
					double D = 0; memcpy_s(&D, sizeof(D), P.KeySpace, sizeof(D));
					Enc.AddDouble(D);
				}
				else if (P.Size == sizeof(unsigned int)) {
					Enc.AddUInt(GetUIntElement(P));
				}
				else {
					std::string S((const char*)P.KeySpace, P.Size);
					Enc.AddString(S.c_str());
				}
			}

			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = Enc.Size();
			ResizeElementFunction(U, Range);
			memcpy_s(Range.KeySpace, Range.Size, Enc.Data(), Enc.Size());
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}

		// Domain = {字节流元素}；Range = {指令数, 首条控键码}
		bool WidgetDecodeCmdFunction(Element& Domain, Element& Range)
		{
			if (GetEleOrderSize(Domain) < 1) return false;
			Element& B = GetEleOrder(Domain, 0);
			if (B.KeySpace == nullptr || B.Size < sizeof(unsigned int)) return false;

			WidgetCmdDecoder Dec;
			if (!Dec.Parse((const unsigned char*)B.KeySpace, B.Size)) return false;
			unsigned int Code = 0;
			WidgetCmdItem Item;
			if (Dec.CmdCount() > 0 && Dec.CmdAt(0, Item)) Code = Item.CmdCode;

			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, Range);
			ReleaseElementFunction(EmptyElement, U);

			// 输出两槽：槽0 = 指令数，槽1 = 首条控键码。
			// 注意 UIntNewElementOrderFunction 建的是「元素序」，槽本身不是 UInt：
			// 直接 |= UInt 元素会被当元素搬运（读完得到原始字节而非数值），
			// 故用 ResizeElementFunction 把槽改成 4 字节再写数值。
			unsigned int OutCount = Dec.CmdCount();
			unsigned int OutCode = Code;
			Element U4;
			NewUIntElementFunction(EmptyElement, U4);
			GetUIntElement(U4) = sizeof(unsigned int);
			ResizeElementFunction(U4, GetEleOrder(Range, 0));
			memcpy_s(GetEleOrder(Range, 0).KeySpace, sizeof(unsigned int),
				&OutCount, sizeof(unsigned int));
			GetUIntElement(U4) = sizeof(unsigned int);
			ResizeElementFunction(U4, GetEleOrder(Range, 1));
			memcpy_s(GetEleOrder(Range, 1).KeySpace, sizeof(unsigned int),
				&OutCode, sizeof(unsigned int));
			ReleaseElementFunction(EmptyElement, U4);
			return true;
		}
	}
}

extern "C" {
	__declspec(dllexport) Q_A::Map ImGuiWidgetVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::ImGuiWidgetDetail::ImGuiWidgetVersionFunction);
	__declspec(dllexport) Q_A::Map WidgetEncodeCmd(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiWidgetDetail::WidgetEncodeCmdFunction);
	__declspec(dllexport) Q_A::Map WidgetDecodeCmd(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ImGuiWidgetDetail::WidgetDecodeCmdFunction);
}