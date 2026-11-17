#include"Constant.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	// 共享注册体：Domain = {语境SI, 键, [值], EES}。
	// 键未注册 → 登录键 + 排序检索器；随后把值的独立副本 Put 进语境。
	// （Empty 常量放空元素占位——语义即"存在但无值"。）
	static bool ConstantLoginPut(Element& Domain, Element& Range, bool HasValue)
	{
		Element& ContextSI = GetEleOrder(Domain, 0);
		Element& Key = GetEleOrder(Domain, 1);
		Element& Value = GetEleOrder(Domain, 2);
		Element& EES = HasValue ? GetEleOrder(Domain, 3) : GetEleOrder(Domain, 2);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= ContextSI;
		GetEleOrder(ParaOrder, 1) |= Key;
		GetEleOrder(ParaOrder, 2) |= EES;

		// 探测键注册态：Read 视图探测（未注册抛 Element 异常），命中置空视图。
		Element Probe;
		ZeroElementFunction(EmptyElement, Probe);
		bool Registered = true;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, Probe);
		}
		catch (...) {
			Registered = false;
		}
		ZeroElementFunction(EmptyElement, Probe);

		if (!Registered) {
			Element LoginPair;
			NewOrderedPairFunction(EmptyElement, LoginPair);
			GetEleOrder(LoginPair, 0) |= ContextSI;
			GetEleOrder(LoginPair, 1) |= Key;
			LoginElementEnvironmentSearcherFunction(LoginPair, EES);
			ReleaseElementFunction(EmptyElement, LoginPair);
			SortElementEnvironmentSearcherFunction(EmptyElement, EES);
		}

		Element Copy;
		if (HasValue) {
			// 值元素是参数绑定视图——必须深拷贝后移交（Put 为 &= 移动语义）。
			CopyElementFunction(Value, Copy);
		}
		else {
			ZeroElementFunction(EmptyElement, Copy);
		}
		GetEleOrder(ParaOrder, 0) |= ContextSI;
		GetEleOrder(ParaOrder, 1) |= Key;
		GetEleOrder(ParaOrder, 2) &= Copy;
		PutElementEnvironmentSearcherFunction(ParaOrder, EES);

		if (NullElementSetTest(Range, NullElementSet)) {
			NewUIntElementFunction(EmptyElement, Range);
		}
		GetUIntElement(Range) = 1;

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool ConstantLoginStringFunction(Element& Domain, Element& Range)
	{
		return ConstantLoginPut(Domain, Range, true);
	}

	bool ConstantLoginUIntFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 2).Size != sizeof(unsigned int)) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		return ConstantLoginPut(Domain, Range, true);
	}

	bool ConstantLoginSuperIndexFunction(Element& Domain, Element& Range)
	{
		return ConstantLoginPut(Domain, Range, true);
	}

	bool ConstantLoginBoolFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 2).Size != sizeof(bool)) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		return ConstantLoginPut(Domain, Range, true);
	}

	bool ConstantLoginEmptyFunction(Element& Domain, Element& Range)
	{
		return ConstantLoginPut(Domain, Range, false);
	}

	// 8 比特常量：写 EES 的 8Bit 引用槽（SubEES_8Bit_Code 0..11）。
	//
	// 为什么不能用 UInt 版：8Bit 槽的量是**单字节**（Get8BitElement 解引用为
	// unsigned char），而 UInt 是 4 字节。用 UInt 写进去会多写 3 个零字节，
	// 靠后的字节被当成下一个槽的引用代码。
	bool ConstantLogin8BitFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 2).Size != 1) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		// 复用共享注册体：CopyElementFunction 按 Size 逐字节拷贝，
		// 所以 1 字节的值会原样落成 1 字节。
		return ConstantLoginPut(Domain, Range, true);
	}
}

extern "C" {
	// 五个基础类型的常量注册映射——以未修饰名导出供符号表桥接解析。
	// Domain={语境SI, 键, 值, EES}（Empty={语境SI, 键, EES}）；Range=输出 UInt。
	__declspec(dllexport) Q_A::Map ConstantLoginString(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLoginStringFunction);
	__declspec(dllexport) Q_A::Map ConstantLoginUInt(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLoginUIntFunction);
	__declspec(dllexport) Q_A::Map ConstantLoginSuperIndex(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLoginSuperIndexFunction);
	__declspec(dllexport) Q_A::Map ConstantLoginBool(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLoginBoolFunction);
	__declspec(dllexport) Q_A::Map ConstantLoginEmpty(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLoginEmptyFunction);
	__declspec(dllexport) Q_A::Map ConstantLogin8Bit(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::ConstantLogin8BitFunction);
}
