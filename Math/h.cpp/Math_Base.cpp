#include"Math_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<set>
#include<string>

namespace Q_A {

	bool IntSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(int);
	}

	Set IntSet(EmptyElement, IntSetTest);

	bool TwoIntPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			return IntSetTest(GetEleOrder(Ele, 0),IntSet) && IntSetTest(GetEleOrder(Ele, 1),IntSet);
		}
		return false;
	}

	Set TwoIntPairSet(EmptyElement, TwoIntPairSetTest);

	bool TwoUIntPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			return UIntSetTest(GetEleOrder(Ele, 0), UIntSet) && UIntSetTest(GetEleOrder(Ele, 1), UIntSet);
		}
		return false;
	}

	Set TwoUIntPairSet(EmptyElement, TwoUIntPairSetTest);

	bool TwoUIntSymmetryFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, 0)) = GetUIntElement(GetEleOrder(Domain, 1));
		GetUIntElement(GetEleOrder(Range, 1)) = GetUIntElement(GetEleOrder(Domain, 0));
		return true;
	}

	Map TwoUIntSymmetry(&TwoUIntPairSet, &TwoUIntPairSet, TwoUIntSymmetryFunction);

// Operand readiness for the int operators.
//
// A Login slot that has not been published yet carries its own KEY NAME as
// a placeholder (SeedSandboxLoginVars, "key is the value"). Reading the
// first four bytes of that yields 0x7265704F ("Oper"), which is exactly the
// garbage answers seen in failing runs.
//
// The check cannot use Size: the value slot is a fixed 14-byte layout
// ([4-byte value]["andResult" + NUL]) and "OperandResult" is also 13 chars +
// NUL, i.e. the same 14 bytes as the key name. Printable ASCII in the first
// four bytes identifies the placeholder reliably -- a genuine int that large
// never occurs in this pipeline.
static bool IntOperandIsValue(Element& E)
{
	if (E.KeySpace == nullptr || E.Size < sizeof(int)) return false;
	unsigned int V = 0;
	memcpy(&V, E.KeySpace, sizeof(unsigned int));
	if (V == 0xDEADBEEFu) return false;
	bool AllPrintableAscii = true;
	for (unsigned int i = 0; i < sizeof(int); i++) {
		unsigned char c = (unsigned char)E.KeySpace[i];
		if (!(c >= 0x20 && c < 0x7F)) {
			AllPrintableAscii = false;
			break;
		}
	}
	if (AllPrintableAscii) return false;
	return true;
}

static bool IntOperandsReady(Element& Domain)
{
	if (GetEleOrderSize(Domain) < 2) return false;
	Element& A = GetEleOrder(Domain, 0);
	Element& B = GetEleOrder(Domain, 1);
	if (IntOperandIsValue(A) && IntOperandIsValue(B)) return true;
	// Deferred-operand fingerprint: names the exact shape pair that made an
	// operator back off, so a stall is attributable instead of mysterious.
	{
		static std::set<std::string> Seen;
		char S[96];
		sprintf_s(S, sizeof(S), "szA=%u szB=%u", A.Size, B.Size);
		if (Seen.size() < 32 && Seen.insert(S).second) {
			fprintf(stderr, "[OPND] not-ready %s", S);
			fputc(10, stderr); fflush(stderr);
		}
	}
	return false;
}

	static void MathMakeUIntRange(Element& Range)
	{
		if (Range.KeySpace == nullptr || Range.Size != sizeof(unsigned int)) {
			ZeroElementFunction(EmptyElement, Range);
			NewUIntElementFunction(EmptyElement, Range);
		}
	}

	bool TwoIntAddFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		MathMakeUIntRange(Range);
		GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) + GetIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map TwoIntAdd(&TwoIntPairSet, &IntSet, TwoIntAddFunction);

	bool TwoIntSubFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		MathMakeUIntRange(Range);
		GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) - GetIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map TwoIntSub(&TwoIntPairSet, &IntSet, TwoIntSubFunction);

	bool TwoIntMulFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		MathMakeUIntRange(Range);
		GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) * GetIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map TwoIntMul(&TwoIntPairSet, &IntSet, TwoIntMulFunction);

	bool TwoIntDivFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		if (GetIntElement(GetEleOrder(Domain, 1)) == 0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		MathMakeUIntRange(Range);
		GetIntElement(Range) = GetIntElement(GetEleOrder(Domain, 0)) / GetIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map TwoIntDiv(&TwoIntPairSet, &IntSet, TwoIntDivFunction);

	bool IntIsZeroFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			NewBoolElementFunction(EmptyElement, Range);
		}
		GetBoolElement(Range) =
			!NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet) &&
			GetIntElement(GetEleOrder(Domain, 0)) == 0;
		return true;
	}

	Map IntIsZero(&ElementOrderSet, &BoolSet, IntIsZeroFunction);

	bool UIntAddFunction(Element& Domain, Element& Range)
	{
		MathMakeUIntRange(Range);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) + GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntAdd(&OrderedPairSet, &UIntSet, UIntAddFunction);

	bool UIntSubFunction(Element& Domain, Element& Range)
	{
		MathMakeUIntRange(Range);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) - GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntSub(&OrderedPairSet, &UIntSet, UIntSubFunction);

	bool UIntMulFunction(Element& Domain, Element& Range)
	{
		MathMakeUIntRange(Range);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) * GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntMul(&OrderedPairSet, &UIntSet, UIntMulFunction);

	bool UIntDivFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 1)) == 0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		MathMakeUIntRange(Range);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) / GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntDiv(&OrderedPairSet, &UIntSet, UIntDivFunction);

	// ===== 基础数学库扩展 =====
	bool UIntModFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 1)) == 0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		MathMakeUIntRange(Range);
		GetUIntElement(Range) =
			GetUIntElement(GetEleOrder(Domain, 0)) % GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntMod(&OrderedPairSet, &UIntSet, UIntModFunction);

	bool IntModFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		if (GetIntElement(GetEleOrder(Domain, 1)) == 0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		MathMakeUIntRange(Range);
		GetIntElement(Range) =
			GetIntElement(GetEleOrder(Domain, 0)) % GetIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map IntMod(&TwoIntPairSet, &IntSet, IntModFunction);

	// 幂：快速幂（指数为 0 得 1；无符号自然溢出语义）。
	bool UIntPowFunction(Element& Domain, Element& Range)
	{
		unsigned int Base = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int Exp = GetUIntElement(GetEleOrder(Domain, 1));
		unsigned int Acc = 1;
		while (Exp) {
			if (Exp & 1u) { Acc *= Base; }
			Base *= Base;
			Exp >>= 1;
		}
		MathMakeUIntRange(Range);
		GetUIntElement(Range) = Acc;
		return true;
	}

	Map UIntPow(&OrderedPairSet, &UIntSet, UIntPowFunction);

	bool IntPowFunction(Element& Domain, Element& Range)
	{
		if (!IntOperandsReady(Domain)) return false;
		int Base = GetIntElement(GetEleOrder(Domain, 0));
		int Exp = GetIntElement(GetEleOrder(Domain, 1));
		if (Exp < 0) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		int Acc = 1;
		while (Exp) {
			if (Exp & 1) { Acc *= Base; }
			Base *= Base;
			Exp >>= 1;
		}
		MathMakeUIntRange(Range);
		GetIntElement(Range) = Acc;
		return true;
	}

	Map IntPow(&TwoIntPairSet, &IntSet, IntPowFunction);

	bool DoubleAddFunction(Element& Domain, Element& Range)
	{
		GetDoubleElement(Range) =
			GetDoubleElement(GetEleOrder(Domain, 0)) + GetDoubleElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map DoubleAdd(&DoublePairSet, &DoubleSet, DoubleAddFunction);

	bool DoubleSubFunction(Element& Domain, Element& Range)
	{
		GetDoubleElement(Range) =
			GetDoubleElement(GetEleOrder(Domain, 0)) - GetDoubleElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map DoubleSub(&DoublePairSet, &DoubleSet, DoubleSubFunction);

	bool DoubleMulFunction(Element& Domain, Element& Range)
	{
		GetDoubleElement(Range) =
			GetDoubleElement(GetEleOrder(Domain, 0)) * GetDoubleElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map DoubleMul(&DoublePairSet, &DoubleSet, DoubleMulFunction);

	bool DoubleDivFunction(Element& Domain, Element& Range)
	{
		double D = GetDoubleElement(GetEleOrder(Domain, 1));
		if (D == 0.0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		GetDoubleElement(Range) = GetDoubleElement(GetEleOrder(Domain, 0)) / D;
		return true;
	}

	Map DoubleDiv(&DoublePairSet, &DoubleSet, DoubleDivFunction);

	bool DoublePowFunction(Element& Domain, Element& Range)
	{
		GetDoubleElement(Range) = pow(
			GetDoubleElement(GetEleOrder(Domain, 0)),
			GetDoubleElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map DoublePow(&DoublePairSet, &DoubleSet, DoublePowFunction);

	bool DoubleModFunction(Element& Domain, Element& Range)
	{
		double D = GetDoubleElement(GetEleOrder(Domain, 1));
		if (D == 0.0) {
			throw Element(ExceptionCode::ZeroDivision, nullptr);
		}
		GetDoubleElement(Range) = fmod(
			GetDoubleElement(GetEleOrder(Domain, 0)), D);
		return true;
	}

	Map DoubleMod(&DoublePairSet, &DoubleSet, DoubleModFunction);

	bool IntSuccessorFunction(Element& Domain, Element& Range)
	{
		return GetIntElement(Range) = GetIntElement(Domain) + 1;
	}

	Map IntSuccessor(&IntSet, &IntSet, IntSuccessorFunction);

	bool IntZeroFunction(Element& Domain, Element& Range)
	{
		GetIntElement(Range) = 0;
		return false;
	}

	Map IntZero(&NullElementSet, &IntSet, IntZeroFunction);

	bool UIntZeroFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = 0;
		return true;
	}

	Map UIntZero(&NullElementSet, &UIntSet, UIntZeroFunction);

	bool DoubleSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(double);
	}

	Set DoubleSet(EmptyElement, DoubleSetTest);

	bool DoublePairSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(double) * 2;
	}

	Set DoublePairSet(EmptyElement, DoublePairSetTest);

	bool RandomByProbabilityDistributionDescriptionPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			if (MapSetTest(GetEleOrder(Ele, 0), MapSet)) {
				if (GetMapElement(GetEleOrder(Ele, 1)).Domain->TestFunction(GetEleOrder(Ele, 0), *GetMapElement(GetEleOrder(Ele, 1)).Domain)) {
					return true;
				}
			}
		}
		return false;
	}

	Set RandomByProbabilityDistributionDescriptionPair(EmptyElement, RandomByProbabilityDistributionDescriptionPairTest);

	std::default_random_engine RandomEngine;

	std::uniform_real_distribution<double> UniformIn_0_1(0, 1);

	bool RandomUniformRealInRangeFunction(Element& Domain, Element& Range)
	{
		double* Section = (double*)Domain.KeySpace;
		return GetDoubleElement(Range) = UniformIn_0_1(RandomEngine) * (Section[1] - Section[0]) + Section[0];
	}

	Map RandomUniformRealInRange(&DoublePairSet, &DoubleSet, RandomUniformRealInRangeFunction);

	bool UIntLessFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) < GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntLess(&TwoUIntPairSet, &BoolSet, UIntLessFunction);

	bool UIntLEFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) <= GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntLE(&TwoUIntPairSet, &BoolSet, UIntLEFunction);

	bool UIntGreaterFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) > GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntGreater(&TwoUIntPairSet, &BoolSet, UIntGreaterFunction);

	bool UIntGEFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map UIntGE(&TwoUIntPairSet, &BoolSet, UIntGEFunction);

	bool TranslateBoolToUIntFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetBoolElement(Domain);
		return false;
	}

	Map TranslateBoolToUInt(&TwoUIntPairSet, &BoolSet, TranslateBoolToUIntFunction);

	bool TwoBoolPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			return BoolSetTest(GetEleOrder(Ele, 0), BoolSet) &&
				BoolSetTest(GetEleOrder(Ele, 1), BoolSet);
		}
		return false;
	}

	Set TwoBoolPair(EmptyElement, TwoBoolPairTest);

	bool BoolOrFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetBoolElement(GetEleOrder(Domain, 0)) || GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map BoolOr(&TwoBoolPair, &BoolSet, BoolOrFunction);

	bool BoolAndFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetBoolElement(GetEleOrder(Domain, 0)) && GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map BoolAnd(&TwoBoolPair, &BoolSet, BoolAndFunction);

	bool BoolXORFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetBoolElement(GetEleOrder(Domain, 0)) ^ GetBoolElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map BoolXOR(&TwoBoolPair, &BoolSet, BoolXORFunction);

	bool BoolNotFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = !GetBoolElement(Domain);
		return false;
	}

	Map BoolNot(&BoolSet, &BoolSet, BoolNotFunction);

	bool SuperIndexLessFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size < GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = true;
		}
		else if (GetEleOrder(Domain, 0).Size > GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
		}
		else {
			for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] == ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					continue;
				}
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] > ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					GetBoolElement(Range) = false;
					return true;
				}
				else {
					GetBoolElement(Range) = true;
					return true;
				}
				
			}
			GetBoolElement(Range) = false;
		}
		return true;
	}

	Map SuperIndexLess(&OrderedPairSet, &BoolSet, SuperIndexLessFunction);

	bool SuperIndexLEFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size < GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = true;
		}
		else if (GetEleOrder(Domain, 0).Size > GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
		}
		else {
			for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] == ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					continue;
				}
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] > ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					GetBoolElement(Range) = false;
					return true;
				}
				else {
					GetBoolElement(Range) = true;
					return true;
				}
			}
			GetBoolElement(Range) = true;
		}
		return true;
	}

	Map SuperIndexLE(&OrderedPairSet, &BoolSet, SuperIndexLEFunction);

	bool SuperIndexGreaterFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size > GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = true;
		}
		else if (GetEleOrder(Domain, 0).Size < GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
		}
		else {
			for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] == ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					continue;
				}
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] < ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					GetBoolElement(Range) = false;
					return true;
				}
				else {
					GetBoolElement(Range) = true;
					return true;
				}
			}
			GetBoolElement(Range) = false;
		}
		return true;
	}

	Map SuperIndexGreater(&OrderedPairSet, &BoolSet, SuperIndexGreaterFunction);

	bool SuperIndexGEFunction(Element& Domain, Element& Range)
	{
		
		if (GetEleOrder(Domain, 0).Size > GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = true;
		}
		else if (GetEleOrder(Domain, 0).Size < GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
		}
		else {
			for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] == ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					continue;
				}
				if (((unsigned char*)GetEleOrder(Domain, 0).KeySpace)[midI] < ((unsigned char*)GetEleOrder(Domain, 1).KeySpace)[midI]) {
					GetBoolElement(Range) = false;
					return true;
				}
				else {
					GetBoolElement(Range) = true;
					return true;
				}
			}
			GetBoolElement(Range) = true;
		}

		return true;
	}

	Map SuperIndexGE(&OrderedPairSet, &BoolSet, SuperIndexGEFunction);

	bool SuperIndexToUIntFunction(Element& Domain, Element& Range)
	{
		unsigned int Base = 1;

#ifdef _DEBUG
		unsigned int Test;
#endif

		GetUIntElement(Range) = 0;

#ifdef _DEBUG
		Test = GetUIntElement(Range);
#endif

		if (Domain.Size > sizeof(unsigned int)) {
			return false;
		}
		unsigned int midI;
		for (midI = 0; midI < Domain.Size; midI++) {
			GetUIntElement(Range) = GetUIntElement(Range) + (((unsigned int)(((unsigned char*)Domain.KeySpace)[midI])) << ((Domain.Size - 1 - midI) << 3)) + Base - 1;
#ifdef _DEBUG
			Test = GetUIntElement(Range);
#endif

			Base <<= 8;
		}
#ifdef _DEBUG
		Test = GetUIntElement(Range);
#endif
		return true;
	}

	Map SuperIndexToUInt(&SuperIndexSet, &UIntSet, SuperIndexToUIntFunction);

	bool UIntToSuperIndexFunction(Element& Domain, Element& Range)
	{
		unsigned long long midUInt = GetUIntElement(Domain);
		unsigned long long Base = 1ull << 8;
		unsigned int Length = 1;
		while (midUInt >= Base) {
			midUInt = midUInt + 1ull - Base;
			Base <<= 8;
			Length++;
		}
		Range.Size = Length;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		for (unsigned int midI = 0; midI < Range.Size; midI++) {
			Base >>= 8;
			((unsigned char*)Range.KeySpace)[midI] = (unsigned char)(midUInt / Base);
			midUInt %= Base;
		}
		return true;
	}

	Map UIntToSuperIndex(&UIntSet, &NullElementSet, UIntToSuperIndexFunction);

	bool SuperIndexSuccessFunction(Element& Domain, Element& Range)
	{
		/*

		unsigned int midI;
		for (midI = 0; midI < Domain.Size; midI++) {
			if (Domain.KeySpace[midI] != UCHAR_MAX) {
				break;
			}
		}
		if (midI == Domain.Size) {
			Range.Size = Domain.Size + 1;
			Range.KeySpace = new char[Range.Size];
			if (Range.KeySpace == nullptr) {
				throw Element(ExceptionCode::MemoryOut, nullptr);
			}
			for (midI = 0; midI < Range.Size; midI++) {
				Range.KeySpace[midI] = 0;
			}
			return true;
		}
		else {
			bool CarryState = true;
			Range.Size = Domain.Size;
			Range.KeySpace = new char[Range.Size];
			if (Range.KeySpace == nullptr) {
				throw Element(ExceptionCode::MemoryOut, nullptr);
			}
			for (midI = 0; midI < Range.Size; midI++) {
				if (Domain.KeySpace[midI] == UCHAR_MAX && 
					CarryState == true) {
					Range.KeySpace[midI] = 0;
				}
				else {
					Range.KeySpace[midI] = Domain.KeySpace[midI] + 1;
					CarryState = false;
				}
			}

		}

		*/

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		SuperIndexToUIntFunction(Domain, UIntElement);
		GetUIntElement(UIntElement)++;
		UIntToSuperIndexFunction(UIntElement, Range);

		return true;
	}

	Map SuperIndexSuccess(&SuperIndexSet, &NullElementSet, SuperIndexSuccessFunction);

	bool SuperIndexPrecursorFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		SuperIndexToUIntFunction(Domain, UIntElement);
		GetUIntElement(UIntElement)--;
		UIntToSuperIndexFunction(UIntElement, Range);

		return true;
	}

	Map SuperIndexPrecursor(&SuperIndexSet, &NullElementSet, SuperIndexPrecursorFunction);

}