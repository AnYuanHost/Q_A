#include"EES_Base.h"

#include"Math/h.cpp/Math_Base.h"

#include"ElementEnvironment.h"
#include"SubEES_LexOrder.h"

#include"ESM_Exception.h"

#include"SubEES_8Bit.h"

namespace Q_A {
	using namespace EES_Base_Struct;

	bool ElementEnvironmentSearcherTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (Ele.Size == sizeof(Element) * 5) {
				if (ElementOrderSetTest(GetEleOrder(Ele, EESSubEES), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, EESParameter), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, EESGetMap), ElementOrderSet)) {
					Element* EleOrder;
					unsigned int midI, midJ, OrderSize, MapOrderSize;
					OrderSize = GetEleOrder(Ele, EESSubEES).Size / sizeof(Element);
					EleOrder = &GetEleOrder(Ele, EESSubEES);
					for (midI = 0; midI < OrderSize; midI++) {
						if (ElementOrderSetTest(GetEleOrder(*EleOrder, midI), ElementOrderSet)) {
							if (GetEleOrder(*EleOrder, midI).Size == sizeof(Element) * 3) {
								if (SuperIndexSetTest(GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESSuperIndex), SuperIndexSet) &&
									ElementOrderSetTest(
										GetEleOrder(GetEleOrder(*EleOrder, midI), SubEESMap), ElementOrderSet
									)) {
									return true;
								}
								else return false;
							}
							else return false;
						}
						else return false;
					}
					EleOrder = &GetEleOrder(GetEleOrder(Ele, EESGetMap), SISMap);
					OrderSize = EleOrder->Size;
					for (midI = 0; midI < OrderSize; midI++) {
						MapOrderSize = GetEleOrder(*EleOrder, midI).Size / sizeof(Element);
						for (midJ = 0; midJ < MapOrderSize; midJ++) {
							if (!MapSetTest(
								GetEleOrder(GetEleOrder(*EleOrder, midI), midJ),
								MapSet
							)) {
								return false;
							}
						}
					}

					Element BoolState;
					NewBoolElementFunction(EmptyElement, BoolState);

					if (GetMapElement(GetEleOrder(GetEleOrder(*EleOrder, SISMap), SISTest)).MapActive(
						GetEleOrder(Ele, SISOrder),
						BoolState
					)) {
						return false;
					}

					if (!GetBoolElement(BoolState)) {
						ReleaseElementFunction(EmptyElement, BoolState);
						return false;
					}

					EleOrder = &GetEleOrder(GetEleOrder(Ele, EESGetMap), EEMap);
					OrderSize = EleOrder->Size;
					for (midI = 0; midI < OrderSize; midI++) {
						MapOrderSize = GetEleOrder(*EleOrder, midI).Size / sizeof(Element);
						for (midJ = 0; midJ < MapOrderSize; midJ++) {
							if (!MapSetTest(
								GetEleOrder(GetEleOrder(*EleOrder, midI), midJ),
								MapSet
							)) {
								return false;
							}
						}
					}

					return true;
				}
			}
		}
		return false;
	}

	Set ElementEnvironmentSearcher(EmptyElement, ElementEnvironmentSearcherTest);
	
	bool SuperIndexSearcherTestFunction(Element& Domain, Element& Range)
	{
		if (ElementOrderSetTest(Domain, ElementOrderSet)) {
			GetBoolElement(Range) = true;
		}

		GetBoolElement(Range) = false;

		return true;
	}

	Map SuperIndexSearcherTest(&UniversalSet, &BoolSet, SuperIndexSearcherTestFunction);

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range) {

		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		GetUIntElement(midUIntElement) = 5;

		UIntNewElementOrderFunction(midUIntElement, Range);

		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESEnvironment));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESSubEES));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, SISOrder));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESParameter));
		ZeroElementFunction(EmptyElement, GetEleOrder(Range, EESGetMap));

		GetUIntElement(midUIntElement) = 1;

		UIntNewElementOrderFunction(midUIntElement, GetEleOrder(Range, EESParameter));

		NewEES_SISParameterFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter));

		NewEES_SISOrderFunction(EmptyElement, GetEleOrder(Range, SISOrder));
		
	#define MapOrderSize 2

		GetUIntElement(midUIntElement) = MapOrderSize;
		UIntNewElementOrderFunction(midUIntElement, GetEleOrder(Range, EESGetMap));

		NewEES_SISMapFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap));
		
		return true;
	}

	Map NewElementEnvironmentSearcher(&NullElementSet, &NullElementSet, NewElementEnvironmentSearcherFunction);

	bool NewEES_SISParameterFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 7;

		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISPageSize));
		GetUIntElement(GetEleOrder(Range, SISPageSize)) = 16;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISExpandSize));
		GetUIntElement(GetEleOrder(Range, SISExpandSize)) = 2;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISRetainSize));
		GetUIntElement(GetEleOrder(Range, SISRetainSize)) = 3;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISNextAddress));
		GetUIntElement(GetEleOrder(Range, SISNextAddress)) = 0;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISPageEnd));
		GetUIntElement(GetEleOrder(Range, SISPageEnd)) = 0;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISEnd));
		GetUIntElement(GetEleOrder(Range, SISEnd)) = 0;
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, SISLazySize));

		return true;
	}

	Map NewEES_SISParameter(&NullElementSet, &NullElementSet, NewEES_SISParameterFunction);

	bool NewEES_SISOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 16 << 1;

		for (unsigned int midI = 0; midI < 3; midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, midI));
		}

		return true;
	}

	Map NewEES_SISOrder(&NullElementSet, &NullElementSet, NewEES_SISOrderFunction);

	bool NewEES_SISMapFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SISMapSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < SISMapSize; midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}

		GetEleOrder(Range, SISTest).KeySpace			= (char*)&SuperIndexSearcherTest;
		GetEleOrder(Range, SISNext).KeySpace			= (char*)&NextEES_SIS;
		GetEleOrder(Range, SISSelect).KeySpace			= (char*)&SelectEES_SIS;
		GetEleOrder(Range, SISLogin).KeySpace			= (char*)&LoginEES_SIS;
		GetEleOrder(Range, SISLogout).KeySpace			= (char*)&LogoutEES_SIS;
		GetEleOrder(Range, SISSort).KeySpace			= (char*)&SortEES_SIS;
		GetEleOrder(Range, SISGetLeastSI).KeySpace		= (char*)&EES_SISGetLeastSuperIndex;
		GetEleOrder(Range, SISRetain).KeySpace			= (char*)&EES_SISRetain;
		GetEleOrder(Range, SISNewAddress).KeySpace		= (char*)&NewUIntElement;
		GetEleOrder(Range, SISFirstAddress).KeySpace	= (char*)&UIntZero;
		GetEleOrder(Range, SISSuccessAddress).KeySpace	= (char*)&EES_SISAddressNext;
		GetEleOrder(Range, SISReleaseAddress).KeySpace	= (char*)&ReleaseElement;
		GetEleOrder(Range, SISDefragment).KeySpace		= (char*)&DefragmentEES_SIS;
		GetEleOrder(Range, SISGetSuperIndex).KeySpace	= (char*)&GetSuperIndexEES_SIS;
		GetEleOrder(Range, SISGetUInt).KeySpace			= (char*)&GetUIntEES_SIS;
		GetEleOrder(Range, SISReadUInt).KeySpace		= (char*)&ReadUIntEES_SIS;
		GetEleOrder(Range, SISPutSuperIndex).KeySpace	= (char*)&PutSuperIndexEES_SIS;
		GetEleOrder(Range, SISPutUInt).KeySpace			= (char*)&PutUIntEES_SIS;
		GetEleOrder(Range, SISFEAddress).KeySpace		= (char*)&EES_SISFEAddress;
		return true;
	}

	Map NewEES_SISMap(&NullElementSet, &NullElementSet, NewEES_SISMapFunction);

	bool PutEESEnvironmentFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, EESEnvironment), NullElementSet)) {
			return true;
		}
		GetEleOrder(Range, EESEnvironment) &= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutEESEnvironment(&OrderedPairSet, &ElementEnvironmentSearcher, PutEESEnvironmentFunction);

	bool GetEESEnvironmentFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, EESEnvironment), NullElementSet)) {
			return true;
		}
		Range &= GetEleOrder(Domain, EESEnvironment);
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, EESGetMap), EEMap));
		return true;
	}

	Map GetEESEnvironment(&ElementEnvironmentSearcher, &NullElementSet, GetEESEnvironmentFunction);

	bool ApplySubEESSuperIndexFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element NewOrder;

		unsigned int Max = 0;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, EESSubEES)); midI++) {
			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESSubEES), midI), SubEESSuperIndex), UIntElement);
		
			if (GetUIntElement(UIntElement) > Max) {
				Max = GetUIntElement(UIntElement);
			}
		}

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, EESSubEES)) + 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, EESSubEES)); midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Domain, EESSubEES), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, EESSubEES));
		GetEleOrder(Domain, EESSubEES) &= NewOrder;

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Domain, EESSubEES), midI));

		GetUIntElement(UIntElement) = Max + 1;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESSubEES), midI), SubEESSuperIndex));

		UIntToSuperIndexFunction(UIntElement, Range);

		return true;
	}

	Map ApplySubEESSuperIndex(&ElementEnvironmentSearcher, &NullElementSet, ApplySubEESSuperIndexFunction);

	bool LoginSubEESEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, SubEESSuperIndex);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				break;
			}
		}

		if (midI != OrderSize) {

			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle), NullElementSet)) {

				Element midException;
				NewException_ESMDefaultFunction(EmptyElement, midException);
				GetESMException(midException) = ExcESMLoginDuplicate;
				throw midException;

			}
			else {
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle) &= GetEleOrder(Domain, SubEESEle);
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESMap) &= GetEleOrder(Domain, SubEESMap);

				return true;
			}
		}

		Element midOrdered;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = OrderSize + 1;
		UIntNewElementOrderFunction(UIntElement, midOrdered);

		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(midOrdered, midI) &= GetEleOrder(GetEleOrder(Range, SubEESEle), midI);
		}

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(midOrdered, OrderSize));
		CopyElementFunction(GetEleOrder(Domain, SubEESSuperIndex), GetEleOrder(GetEleOrder(midOrdered, OrderSize), SubEESSuperIndex));
		GetEleOrder(GetEleOrder(midOrdered, OrderSize), SubEESEle) &= GetEleOrder(Domain, SubEESEle);
		GetEleOrder(GetEleOrder(midOrdered, OrderSize), SubEESMap) &= GetEleOrder(Domain, SubEESMap);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EESSubEES));
		GetEleOrder(Range, EESSubEES) &= midOrdered;

		return true;
	}

	Map LoginSubEESEES(&ElementOrderSet, &ElementEnvironmentSearcher, LoginSubEESEESFunction);

	bool LogoutSubEESEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize = GetEleOrder(GetEleOrder(Domain, 1), SubEESEle).Size / sizeof(Element);
		unsigned int SubEESIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SubEESEle), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == OrderSize) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMLoginDuplicate;
			throw midException;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESSubEES), SubEESIndex), SubEESEle);

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESSubEES), SubEESIndex), SubEESSuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESSubEES), SubEESIndex), SubEESMap));

		Element midOrdered;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = OrderSize - 1;
		UIntNewElementOrderFunction(UIntElement, midOrdered);

		for (midI = 0; midI < SubEESIndex; midI++) {
			GetEleOrder(midOrdered, midI) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SubEESEle), midI);
		}
		for (midI++; midI < OrderSize; midI++) {
			GetEleOrder(midOrdered, midI - 1) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SubEESEle), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, 1), EESSubEES));
		GetEleOrder(GetEleOrder(Domain, 1), EESSubEES) &= midOrdered;

		return true;
	}

	Map LogoutSubEESEES(&OrderedPairSet, &NullElementSet, LogoutSubEESEESFunction);

	bool LoginElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, EndFlag;
		unsigned int SubEESIndex;

		EndFlag = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);

		Element EqualPair;
		NewOrderedPairFunction(EmptyElement, EqualPair);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element LoginSuperIndex;
		Element EENIndex;
		NewUIntElementFunction(EmptyElement, EENIndex);

		GetEleOrder(EqualPair, 0) |= GetEleOrder(Domain, 0);

		for (midI = 0; midI < EndFlag; midI++) {
			GetEleOrder(EqualPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), midI), SubEESSuperIndex);
			ElementEqualFunction(EqualPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}
		if (midI == EndFlag) {
			return false;
		}

		SubEESIndex = midI;

		{

			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EENewAddress)).MapActive(
				EmptyElement,
				EENIndex
			);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EEExpand)).MapActive(
				GetEleOrder(Range, EESEnvironment),
				EENIndex
			);
		}


		GetEleOrder(ParaPair, 0) |= EENIndex;
		GetEleOrder(ParaPair, 1) |= Range;
		unsigned int LEESF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISLogin)).MapActive(
				ParaPair,
				LoginSuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEESF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}
		

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= LoginSuperIndex;
		unsigned int LEESF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), 			SubEESMap), SubEESLogin)).MapActive(
				ParaPair,
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle)
			);
		}
		catch (Element& ExceptionElement) {

			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEESF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}


		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), 		EEMap), EEReleaseAddress)).MapActive(
			EmptyElement,
			EENIndex
		);

		return true;
	}

	Map LoginElementEnvironmentSearcher(&OrderedPairSet, &ElementEnvironmentSearcher, LoginElementEnvironmentSearcherFunction);

	bool LogoutElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int SubEESIndex;
		unsigned int OrderSize;

		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element midSuperIndex;
		ZeroElementFunction(EmptyElement, midSuperIndex);
		Element midUIntAddress;
		NewUIntElementFunction(EmptyElement, midUIntAddress);

		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			SuperIndexToUIntFunction(EmptyElement, UIntElement);

			unsigned int UIntTest = GetUIntElement(UIntElement);
			if (UIntTest == 101 + 0xffff + 1) {
				UIntTest = UIntTest;
			}
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		OrderSize = GetEleOrder(Range, SubEESEle).Size / sizeof(Element);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolState);
			if (GetBoolElement(BoolState)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == OrderSize) {
			return true;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle);
		{
			Element& _K = GetEleOrder(Domain, 1);
			char _kb[64]; unsigned int _kp=0;
			if (_K.KeySpace) for (unsigned int _bi=0; _bi<_K.Size && _bi<24 && _kp<60; _bi++)
				_kp += (unsigned int)sprintf_s(_kb+_kp, sizeof(_kb)-_kp, "%02X", (unsigned char)_K.KeySpace[_bi]);
			_kb[_kp]=0;
			fprintf(stderr, "[LOGOUT] key=%s sz=%u\n", _kb, _K.Size); fflush(stderr);
		}
unsigned int LEESF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SubEESEle), SubEESIndex), SubEESMap), SubEESLogout)).MapActive(
				ParaPair,
				midSuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair,1)) = LEESF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
			
		}

		if (NullElementSetTest(midSuperIndex, NullElementSet)) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMSelect;
			throw midException;
			return true;
		}

		unsigned int LEESF_1 = __LINE__ + 1;
		try {
			GetEleOrder(ParaPair, 0) |= midSuperIndex;
			GetEleOrder(ParaPair, 1) |= Range;
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISLogout)).MapActive(
				ParaPair,
				midUIntAddress
			);
		}catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair,1)) = LEESF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(midUIntAddress) == UINT_MAX) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMSelect;
			throw midException;
			return true;
		}

		return true;
	}

	Map LogoutElementEnvironmentSearcher(&OrderedPairSet, &ElementEnvironmentSearcher, LogoutElementEnvironmentSearcherFunction);;

	static bool DiagPutOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_DIAG_EES");
			On = (E != nullptr) ? 1 : 0;
			free(E);
		}
		return On != 0;
	}

	static void DbgFmtKey(const Element& K, char* Out, size_t OutSz)
	{
		size_t n = 0;
		unsigned int len = K.KeySpace != nullptr ? K.Size : 0;
		if (len > 20) len = 20;
		for (unsigned int i = 0; i < len && n + 5 < OutSz; i++) {
			unsigned char c = (unsigned char)K.KeySpace[i];
			if (c >= 0x20 && c < 0x7F) Out[n++] = (char)c;
			else { Out[n++] = '\\'; Out[n++] = 'x'; Out[n++] = "0123456789ABCDEF"[c >> 4]; Out[n++] = "0123456789ABCDEF"[c & 0xF]; }
		}
		Out[n] = 0;
	}

	bool ReadElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Element ParameterPair;
		NewOrderedPairFunction(EmptyElement, ParameterPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element SubEESAddress;
		Element SISAddress;

		Element ZeroElement;

		Element Information;

		unsigned int midI;
		unsigned int SubEESIndex;

		unsigned int SubEESNumber = GetEleOrder(GetEleOrder(Domain, 2), EESSubEES).Size / sizeof(Element);

		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParameterPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == SubEESNumber) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), NewSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);
		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESEle);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESSelect)).MapActive(
			ParameterPair,
			SubEESAddress
		);
		GetEleOrder(ParameterPair, 0) |= SubEESAddress;
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESOutTest)).MapActive(
			ParameterPair,
			BoolElement
		);
		if (GetBoolElement(BoolElement)) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESReadSuperIndex)).MapActive(
			ParameterPair,
			Information
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), ReleaseSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			SISAddress
		);
		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(Domain, 2);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISSelect)).MapActive(
			ParameterPair,
			SISAddress
		);
		GetEleOrder(ParameterPair, 0) |= SISAddress;
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISReadUInt)).MapActive(
			ParameterPair,
			Information
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISReleaseAddress)).MapActive(
			EmptyElement,
			SISAddress
		);

		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(Domain, 2), EESEnvironment);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), EEMap), EEReadElement)).MapActive(
			ParameterPair,
			Range
		);
		if (DiagPutOn()) { char KB[96]; DbgFmtKey(GetEleOrder(Domain, 1), KB, sizeof(KB)); fprintf(stderr, "[EES] read ssi=%u k=%s outsz=%u ks=%p%c", SubEESIndex, KB, Range.Size, (void*)Range.KeySpace, 10); fflush(stderr); }

		ZeroElementFunction(EmptyElement, ZeroElement);
		ZeroElementFunction(EmptyElement, Information);

		return true;
	}

	Map ReadElementEnvironmentSearcher(&ElementOrderSet, &NullElementSet, ReadElementEnvironmentSearcherFunction);

	bool GetElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Element ParameterPair;
		NewOrderedPairFunction(EmptyElement, ParameterPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element SubEESAddress;
		Element SISAddress;

		Element ZeroElement;

		Element Information;

		unsigned int midI;
		unsigned int SubEESIndex;

		unsigned int SubEESNumber = GetEleOrder(GetEleOrder(Domain, 2), EESSubEES).Size / sizeof(Element);

		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParameterPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == SubEESNumber) {
			if (DiagPutOn()) { char KB[96]; DbgFmtKey(GetEleOrder(Domain, 1), KB, sizeof(KB)); fprintf(stderr, "[EES] get MISS ssi=- k=%s%c", KB, 10); fflush(stderr); }
			throw Element(ExceptionCode::OrderOut, nullptr);
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), NewSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);

		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESEle);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESSelect)).MapActive(
			ParameterPair,
			SubEESAddress
		);

		/*

			unsigned int UIntTest = GetUIntElement(SubEESAddress);
			UIntTest = UIntTest;
		//}*/

		GetEleOrder(ParameterPair, 0) |= SubEESAddress;
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESOutTest)).MapActive(
			ParameterPair,
			BoolElement
		);
		if (GetBoolElement(BoolElement)) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESReadSuperIndex)).MapActive(
			ParameterPair,
			Information
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESMap), ReleaseSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			SISAddress
		);
		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(Domain, 2);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISSelect)).MapActive(
			ParameterPair,
			SISAddress
		);
		GetEleOrder(ParameterPair, 0) |= SISAddress;
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISReadUInt)).MapActive(
			ParameterPair,
			Information
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), SISMap), SISReleaseAddress)).MapActive(
			EmptyElement,
			SISAddress
		);

		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(Domain, 2), EESEnvironment);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESGetMap), EEMap), EEGetElement)).MapActive(
			ParameterPair,
			Range
		);
		if (DiagPutOn()) { char KB[96]; DbgFmtKey(GetEleOrder(Domain, 1), KB, sizeof(KB)); fprintf(stderr, "[EES] get ssi=%u k=%s outsz=%u ks=%p%c", SubEESIndex, KB, Range.Size, (void*)Range.KeySpace, 10); fflush(stderr); }

		ZeroElementFunction(EmptyElement, ZeroElement);
		ZeroElementFunction(EmptyElement, Information);

		return true;
	}

	Map GetElementEnvironmentSearcher(&ElementOrderSet, &NullElementSet, GetElementEnvironmentSearcherFunction);

	bool PutElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		// [PUT] bootstrap-context write fingerprint: only when Domain[0] is the

		// 0xFF00 context SuperIndex {0xFE,0x01} - dump item key + value shape
		// to catch whoever overwrites the KRSPDZ item.
		if (GetEleOrderSize(Domain) >= 3 && Domain.Size >= 3 * sizeof(Element)) {
			Element& Ctx = GetEleOrder(Domain, 0);
			if (Ctx.KeySpace != nullptr && Ctx.Size == 2 &&
				(unsigned char)Ctx.KeySpace[0] == 0xFE &&
				(unsigned char)Ctx.KeySpace[1] == 0x01) {
				Element& KeyE = GetEleOrder(Domain, 1);
				Element& ValE = GetEleOrder(Domain, 2);
				unsigned char K0 = KeyE.KeySpace != nullptr && KeyE.Size > 0
					? (unsigned char)KeyE.KeySpace[0] : 0;
				if (DiagPutOn()) fprintf(stderr, "[PUT] ctx=FF00 ksz=%u k0=%02x vsz=%u vks=%p%c",
					KeyE.Size, K0, ValE.Size, (void*)ValE.KeySpace, 10);
				fflush(stderr);
			}
		}
		Element ParameterPair;
		NewOrderedPairFunction(EmptyElement, ParameterPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element SubEESAddress;
		Element SISAddress;

		Element ZeroElement;

		Element Information;

		unsigned int midI;
		unsigned int SubEESIndex;

		unsigned int SubEESNumber = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);

		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParameterPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}

				if (DiagPutOn()) { char KB[96]; DbgFmtKey(GetEleOrder(Domain, 1), KB, sizeof(KB)); fprintf(stderr, "[EES] put ssi=%u k=%s vsz=%u vks=%p%c", SubEESIndex, KB, GetEleOrder(Domain, 2).Size, (void*)GetEleOrder(Domain, 2).KeySpace, 10); fflush(stderr); }
		if (midI == SubEESNumber) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}

		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s1\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), NewSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);
		GetEleOrder(ParameterPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParameterPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s2\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), SubEESSelect)).MapActive(
			ParameterPair,
			SubEESAddress
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s2b\n"); fflush(stderr); }
		GetEleOrder(ParameterPair, 0) |= SubEESAddress;
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s3 addr=%u\n", GetUIntElement(SubEESAddress)); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), SubEESOutTest)).MapActive(
			ParameterPair,
			BoolElement
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s3b out=%d\n", (int)GetBoolElement(BoolElement)); fflush(stderr); }
		if (GetBoolElement(BoolElement)) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s4\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), SubEESReadSuperIndex)).MapActive(
			ParameterPair,
			Information
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s5\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESMap), ReleaseSubEESAddress)).MapActive(
			EmptyElement,
			SubEESAddress
		);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			SISAddress
		);
		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) |= Range;
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s7\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSelect)).MapActive(
			ParameterPair,
			SISAddress
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s8\n"); fflush(stderr); }
		GetEleOrder(ParameterPair, 0) |= SISAddress;
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISGetUInt)).MapActive(
			ParameterPair,
			ZeroElement
		);
		Information |= ZeroElement;
		GetEleOrder(ParameterPair, 0) |= SISAddress;
		GetEleOrder(ParameterPair, 1) &= ZeroElement;
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s9\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISPutUInt)).MapActive(
			ParameterPair,
			Range
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s10\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISReleaseAddress)).MapActive(
			EmptyElement,
			SISAddress
		);

		GetEleOrder(ParameterPair, 0) |= Information;
		GetEleOrder(ParameterPair, 1) &= GetEleOrder(Domain, 2);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s11\n"); fflush(stderr); }
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EEPutElement)).MapActive(
			ParameterPair,
			GetEleOrder(Range, EESEnvironment)
		);
		if (DiagPutOn()) { fprintf(stderr, "[EES] put-s12\n"); fflush(stderr); }

		ZeroElementFunction(EmptyElement, ZeroElement);
		ZeroElementFunction(EmptyElement, Information);

		return true;
	}

	Map PutElementEnvironmentSearcher(&ElementOrderSet, &ElementEnvironmentSearcher, PutElementEnvironmentSearcherFunction);

	bool GetOccupyElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;

		unsigned int SubEESIndex;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES)); midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 2), EESSubEES), SubEESIndex), SubEESMap), NewSubEESAddress)).MapActive(
			EmptyElement,
			Address
			);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESEle);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESSelect)).MapActive(
				ParaPair,
				Address
			);

		GetEleOrder(ParaPair, 0) |= Address;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 2), EESSubEES), SubEESIndex), SubEESEle);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 2), EESSubEES), SubEESIndex), SubEESMap), SubEESGetOccupy)).MapActive(
				ParaPair,
				Range
			);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 2), EESSubEES), SubEESIndex), SubEESMap), ReleaseSubEESAddress)).MapActive(
				EmptyElement,
				Address
			);

		return true;
	}

	Map GetOccupyElementEnvironmentSearcher(&ElementOrderSet, &UIntSet, GetOccupyElementEnvironmentSearcherFunction);

	bool PutOccupyElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;

		unsigned int SubEESIndex;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, EESSubEES)); midI++) {
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SubEESIndex = midI;
				break;
			}
		}

		if (midI == GetEleOrderSize(GetEleOrder(Range, EESSubEES))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, EESSubEES), SubEESIndex), SubEESMap), NewSubEESAddress)).MapActive(
				EmptyElement,
				Address
			);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, EESSubEES), SubEESIndex), SubEESMap), SubEESSelect)).MapActive(
				ParaPair,
				Address
			);

		GetEleOrder(ParaPair, 0) |= Address;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, EESSubEES), SubEESIndex), SubEESMap), SubEESPutOccupy)).MapActive(
				ParaPair,
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndex), SubEESEle)
			);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, EESSubEES), SubEESIndex), SubEESMap), ReleaseSubEESAddress)).MapActive(
				ParaPair,
				Address
			);

		return true;
	}


	Map PutOccupyElementEnvironmentSearcher(&ElementOrderSet, &ElementEnvironmentSearcher, PutOccupyElementEnvironmentSearcherFunction);

	bool OccupyElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element DomainOrder;

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, DomainOrder);

		NewBoolElementFunction(EmptyElement, GetEleOrder(DomainOrder, 2));
		GetBoolElement(GetEleOrder(DomainOrder, 2)) = true;

		GetEleOrder(DomainOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainOrder, 1) |= GetEleOrder(Domain, 1);

		PutOccupyElementEnvironmentSearcherFunction(DomainOrder, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainOrder, 2));

		return true;
	}

	Map OccupyElementEnvironmentSearcher(&OrderedPairSet, &ElementEnvironmentSearcher, OccupyElementEnvironmentSearcherFunction);

	bool RelieveOccupyElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element DomainOrder;

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, DomainOrder);

		NewBoolElementFunction(EmptyElement, GetEleOrder(DomainOrder, 2));
		GetBoolElement(GetEleOrder(DomainOrder, 2)) = false;

		GetEleOrder(DomainOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainOrder, 1) |= GetEleOrder(Domain, 1);

		PutOccupyElementEnvironmentSearcherFunction(DomainOrder, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainOrder, 2));

		return true;
	}

	Map RelieveOccupyElementEnvironmentSearcher(&OrderedPairSet, &ElementEnvironmentSearcher, RelieveOccupyElementEnvironmentSearcherFunction);

	bool SortElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize;

		Element* OrderPointer;

		OrderPointer = &GetEleOrder(Range, EESSubEES);

		OrderSize = OrderPointer->Size / sizeof(Element);

		unsigned int SEESF_0 = __LINE__ + 2;
		for (midI = 0; midI < OrderSize; midI++) {
			try {
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(*OrderPointer, midI), SubEESMap), SubEESSort)).MapActive(
					EmptyElement,
					GetEleOrder(GetEleOrder(*OrderPointer, midI), SubEESEle)
				);
			}
			catch (Element& ExceptionElement) {
				try {
					Element midUIntElement;
					NewUIntElementFunction(EmptyElement, midUIntElement);
					GetUIntElement(midUIntElement) = 4;
					Element ExcElement;
					UIntNewElementOrderFunction(midUIntElement, ExcElement);
					NewUIntElementFunction(EmptyElement, GetEleOrder(ExcElement, 0));
					GetUIntElement(GetEleOrder(ExcElement, 0)) = SEESF_0;
					NewException_ESMDefaultFunction(EmptyElement, GetEleOrder(ExcElement, 1));
					GetESMException(GetEleOrder(ExcElement, 1)) = ExcESMForSort;
					GetUIntElement(midUIntElement) = midI;
					GetEleOrder(ExcElement, 2) &= midUIntElement;
					GetEleOrder(ExcElement, 3) &= ExceptionElement;
					throw ExcElement;
				}
				catch (Element& ExcException) {
					throw Element(ExceptionCode::ExceptionException, nullptr);
				}
			}
		}

		unsigned int SEESF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSort)).MapActive(
				EmptyElement,
				Range
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ExcElement;
				NewOrderedPairFunction(EmptyElement, ExcElement);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ExcElement, 0));
				GetUIntElement(GetEleOrder(ExcElement, 0)) = SEESF_1;
				GetEleOrder(ExcElement, 1) &= ExceptionElement;
				throw ExcElement;
			}
			catch (Element& ExcException) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		return true;
	}

	Map SortElementEnvironmentSearcher(&NullElementSet, &ElementEnvironmentSearcher, SortElementEnvironmentSearcherFunction);

	bool DefragmentElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ, midK;
		unsigned int SubEESNumber;
		unsigned int midUInt;
		unsigned int ExcUInt;
		unsigned int LeastSubEESNumber;

		SubEESNumber = GetEleOrder(Range, EESSubEES).Size / sizeof(Element);
		
		unsigned int* SubEESIndexOrder = new unsigned int[SubEESNumber];

		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		GetUIntElement(midUIntElement) = SubEESNumber;
		Element SubEESAddressOrder;
		UIntNewElementOrderFunction(midUIntElement, SubEESAddressOrder);
		Element SubEESEndAddressOrder;
		UIntNewElementOrderFunction(midUIntElement, SubEESEndAddressOrder);
		Element SubEESSuperIndexOrder;
		UIntNewElementOrderFunction(midUIntElement, SubEESSuperIndexOrder);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		UIntNewElementOrderFunction(midUIntElement, ParaOrder);
		Element EndTestPair;
		NewOrderedPairFunction(EmptyElement, EndTestPair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);
		Element ZeroElement, ZeroElement1;
		Element midElement;
		Element LeastSuperIndex;
		Element AddressElement;
		Element EndAddressElement;
		Element OrderSuperIndex;
		Element* ElePointer;

		Element SISAddress;
		Element AimSISAddress;

		if (SubEESIndexOrder == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}

		unsigned int DEESF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, EESGetMap), SISMap), SISGetLeastSI)).MapActive(
					Range,
					LeastSuperIndex
				);
		}
		catch (Element& ExcElement) {

		}

		LeastSubEESNumber = 0;
		unsigned int DEESF_1 = __LINE__ + 2;
		for (midI = 0; midI < SubEESNumber; midI++) {
			try {
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, EESSubEES), midI), SubEESMap), SubEESDefragment)).MapActive(
						EmptyElement,
						GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle)
					);

				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, EESSubEES), midI), SubEESMap), NewSubEESAddress)).MapActive(
						GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
						GetEleOrder(SubEESAddressOrder, LeastSubEESNumber)
					);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, EESSubEES), midI), SubEESMap), FESubEESAddress)).MapActive(
						GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
						GetEleOrder(SubEESAddressOrder, LeastSubEESNumber)
					);

				GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESAddressOrder, LeastSubEESNumber);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, EESSubEES), midI), SubEESMap), SubEESOutTest)).MapActive(
						ParaPair,
						BoolState
					);

				if (GetBoolElement(BoolState)) {
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, EESSubEES), midI), SubEESMap), ReleaseSubEESAddress)).MapActive(
							GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
							GetEleOrder(SubEESAddressOrder, LeastSubEESNumber)
						);
				}
				else {
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, EESSubEES), midI), SubEESMap), NewSubEESAddress)).MapActive(
							GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
							GetEleOrder(SubEESEndAddressOrder, LeastSubEESNumber)
						);
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, EESSubEES), midI), SubEESMap), FESubEESAddress)).MapActive(
							GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
							GetEleOrder(SubEESEndAddressOrder, LeastSubEESNumber)
						);

					SubEESIndexOrder[LeastSubEESNumber] = midI;

					GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESAddressOrder, LeastSubEESNumber);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
						Range, EESSubEES), midI), SubEESEle);
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, EESSubEES), midI), SubEESMap), SubEESGetSuperIndex)).MapActive(
							ParaPair,
							GetEleOrder(SubEESSuperIndexOrder, LeastSubEESNumber)
						);

					GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESSuperIndexOrder, LeastSubEESNumber);
					unsigned int DEESF_2 = __LINE__ + 2;
					for (midJ = 0; midJ < LeastSubEESNumber; midJ++) {
						GetEleOrder(ParaPair, 1) |= GetEleOrder(SubEESSuperIndexOrder, midJ);
						SuperIndexLessFunction(ParaPair, BoolState);
						if (GetBoolElement(BoolState)) {
							ZeroElement &= GetEleOrder(SubEESSuperIndexOrder, LeastSubEESNumber);
							ZeroElement1 &= GetEleOrder(SubEESAddressOrder, LeastSubEESNumber);
							midUInt = SubEESIndexOrder[LeastSubEESNumber];
							for (midK = LeastSubEESNumber; midK > midJ && midK != 0; midK--) {
								GetEleOrder(SubEESSuperIndexOrder, midK) &= GetEleOrder(SubEESSuperIndexOrder, midK - 1);
								GetEleOrder(SubEESAddressOrder, midK) &= GetEleOrder(SubEESAddressOrder, midK - 1);
								SubEESIndexOrder[midK] = SubEESIndexOrder[midK - 1];
							}
							GetEleOrder(SubEESSuperIndexOrder, midJ) &= ZeroElement;
							GetEleOrder(SubEESAddressOrder, midJ) &= ZeroElement1;
							SubEESIndexOrder[midJ] = midUInt;
							break;
						}
					}
					LeastSubEESNumber++;
				}
			}
			catch (Element& ExcElement) {
				try {
					Element midUIntElement;
					NewUIntElementFunction(EmptyElement, midUIntElement);
					GetUIntElement(midUIntElement) = 3;
					Element ExceptionElement;
					UIntNewElementOrderFunction(midUIntElement, ExceptionElement);
					GetUIntElement(midUIntElement) = DEESF_1;
					GetEleOrder(ExceptionElement, 0) &= midUIntElement;
					NewUIntElementFunction(EmptyElement, GetEleOrder(ExceptionElement, 1));
					GetUIntElement(GetEleOrder(ExceptionElement, 1)) = midI;
					GetEleOrder(ExceptionElement, 2) &= ExcElement;
					throw ExcElement;
				}
				catch (Element& ExcException) {
					throw Element(ExceptionCode::ExceptionException, nullptr);
				}
			}
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSort)).MapActive(
			EmptyElement,
			Range
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISDefragment)).MapActive(
			EmptyElement,
			Range
		);

		Element* EleTest;
		unsigned int UIntTest;
		UIntTest = GetUIntElement(GetEleOrder(SubEESAddressOrder, 0));
		UIntTest = GetUIntElement(GetEleOrder(SubEESEndAddressOrder, 0));
		EleTest = &GetEleOrder(SubEESSuperIndexOrder, 0);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			SISAddress
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			AimSISAddress
		);

		unsigned int DEESF_3 = __LINE__ + 3;
		for (midI = 0; midI < SubEESNumber; midI++) {
			ElePointer = &GetEleOrder(GetEleOrder(Range, EESSubEES), midI);
			ExcUInt = 0;

			try {
				GetMapElement(GetEleOrder(GetEleOrder(*ElePointer, SubEESMap), NewSubEESAddress)).MapActive(
					EmptyElement,
					AddressElement
				);

				GetMapElement(GetEleOrder(GetEleOrder(*ElePointer, SubEESMap), FirstSubEESAddress)).MapActive(
					GetEleOrder(*ElePointer, SubEESEle),
					AddressElement
				);

				CopyElementFunction(GetEleOrder(SubEESEndAddressOrder, midI), GetEleOrder(EndTestPair, 0));

				unsigned int SEESF_4 = __LINE__ + 1;
				while (1) {
					try {
						UIntTest = GetUIntElement(AddressElement);
						GetEleOrder(EndTestPair, 1) |= AddressElement;
						UIntLessFunction(EndTestPair, BoolState);
						if (GetBoolElement(BoolState)) {
							break;
						}
						else {
							GetEleOrder(ParaPair, 0) |= AddressElement;
							GetEleOrder(ParaPair, 1) |= GetEleOrder(*ElePointer, SubEESEle);
							GetMapElement(GetEleOrder(GetEleOrder(*ElePointer, SubEESMap), SubEESReadSuperIndex)).MapActive(
								ParaPair,
								OrderSuperIndex
							);
							GetEleOrder(ParaPair, 0) |= OrderSuperIndex;
							GetEleOrder(ParaPair, 1) |= LeastSuperIndex;
							SuperIndexLessFunction(ParaPair, BoolState);
							if (!GetBoolElement(BoolState)) {
								GetEleOrder(ParaPair, 0) |= OrderSuperIndex;
								GetEleOrder(ParaPair, 1) |= Range;
								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSelect)).MapActive(
									ParaPair,
									SISAddress
								);

								ZeroElementFunction(EmptyElement, OrderSuperIndex);

								GetEleOrder(ParaPair, 0) |= AddressElement;
								GetEleOrder(ParaPair, 1) |= GetEleOrder(*ElePointer, SubEESEle);
								GetMapElement(GetEleOrder(GetEleOrder(*ElePointer, SubEESMap), SubEESGetSuperIndex)).MapActive(
									ParaPair,
									ZeroElement
								);
								ReleaseElementFunction(EmptyElement, ZeroElement);

								GetEleOrder(ParaPair, 0) |= SISAddress;
								GetEleOrder(ParaPair, 1) |= Range;
								unsigned int UIntTest = GetUIntElement(AddressElement);
								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISGetSuperIndex)).MapActive(
									ParaPair,
									ZeroElement
								);
								ReleaseElementFunction(EmptyElement, ZeroElement);

								CopyElementFunction(GetEleOrder(SubEESSuperIndexOrder, 0), ZeroElement);

								GetEleOrder(ParaPair, 0) |= AddressElement;
								GetEleOrder(ParaPair, 1) &= GetEleOrder(SubEESSuperIndexOrder, 0);
								GetMapElement(GetEleOrder(GetEleOrder(*ElePointer, SubEESMap), SubEESPutSuperIndex)).MapActive(
									ParaPair,
									GetEleOrder(*ElePointer, SubEESEle)
								);

								GetEleOrder(ParaPair, 0) |= SISAddress;
								GetEleOrder(ParaPair, 1) &= ZeroElement;
								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISPutSuperIndex)).MapActive(
									ParaPair,
									Range
								);

								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSort)).MapActive(
									EmptyElement,
									Range
								);

								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), NewSubEESAddress)).MapActive(
									ParaPair,
									ZeroElement
								);

								GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESAddressOrder, 0);
								GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESEle);
								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), NextSubEESAddress)).MapActive(
									ParaPair,
									ZeroElement
								);

								GetEleOrder(ParaPair, 0) |= ZeroElement;
								GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESEle);
								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), SubEESOutTest)).MapActive(
									ParaPair,
									BoolState
								);

								if (GetBoolElement(BoolState)) {
									GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), ReleaseSubEESAddress)).MapActive(
										EmptyElement,
										ZeroElement
									);
									GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), ReleaseSubEESAddress)).MapActive(
										EmptyElement,
										GetEleOrder(SubEESAddressOrder, 0)
									);
									for (midJ = 1; midJ < LeastSubEESNumber; midJ++) {
										GetEleOrder(SubEESAddressOrder, midJ - 1) &= GetEleOrder(SubEESAddressOrder, midJ);
										GetEleOrder(SubEESSuperIndexOrder, midJ - 1) &= GetEleOrder(SubEESSuperIndexOrder, midJ);
										SubEESIndexOrder[midJ - 1] = SubEESIndexOrder[midJ];
									}
									LeastSubEESNumber--;
								}
								else {
									GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), ReleaseSubEESAddress)).MapActive(
										EmptyElement,
										GetEleOrder(SubEESAddressOrder, 0)
									);
									GetEleOrder(SubEESAddressOrder, 0) &= ZeroElement;

									GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESAddressOrder, 0);
									GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESEle);
									GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), SubEESIndexOrder[0]), SubEESMap), SubEESGetSuperIndex)).MapActive(
										ParaPair,
										GetEleOrder(SubEESSuperIndexOrder, 0)
									);

									GetEleOrder(ParaPair, 0) |= GetEleOrder(SubEESSuperIndexOrder, 0);
									for (midJ = 1; midJ < LeastSubEESNumber; midJ++) {
										GetEleOrder(ParaPair, 1) |= GetEleOrder(SubEESSuperIndexOrder, midJ);
										SuperIndexLessFunction(ParaPair, BoolState);
										if (GetBoolElement(BoolState)) {
											break;
										}
										else {
											SwapElementFunction(GetEleOrder(SubEESSuperIndexOrder, midJ - 1),
												GetEleOrder(SubEESSuperIndexOrder, midJ));
											SwapElementFunction(GetEleOrder(SubEESAddressOrder, midJ - 1),
												GetEleOrder(SubEESAddressOrder, midJ));
											unsigned int midUInt = SubEESIndexOrder[midJ - 1];
											SubEESIndexOrder[midJ - 1] = SubEESIndexOrder[midJ];
											SubEESIndexOrder[midJ] = midUInt;
										}
									}
								}

								GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSort)).MapActive(
									EmptyElement,
									Range
								);
							}

							GetEleOrder(ParaPair, 0) |= AddressElement;
							GetEleOrder(ParaPair, 1) |= GetEleOrder(*ElePointer, SubEESEle);
							GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, EESSubEES), midI), SubEESMap), NewSubEESAddress)).MapActive(
									EmptyElement,
									ZeroElement
								);
							GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, EESSubEES), midI), SubEESMap), NextSubEESAddress)).MapActive(
									ParaPair,
									ZeroElement
								);
							GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
								Range, EESSubEES), midI), SubEESMap), ReleaseSubEESAddress)).MapActive(
									ParaPair,
									AddressElement
								);
							AddressElement &= ZeroElement;
						}
					}
					catch (Element& ExcElement) {

					}
				}

				GetMapElement(GetEleOrder(GetEleOrder(
					*ElePointer, SubEESMap), ReleaseSubEESAddress)).MapActive(
						EmptyElement,
						AddressElement
					);
			}
			catch (Element& ExcElement) {

			}
		}

		Element LeastUInt;
		NewUIntElementFunction(EmptyElement, LeastUInt);

		GetUIntElement(LeastUInt) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageEnd)) *
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize)) +
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISEnd)) -
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISLazySize));

		Element LeastAddress;
		CopyElementFunction(LeastUInt, LeastAddress);

		Element BackAddress;
		CopyElementFunction(LeastAddress, BackAddress);

		Element EEAddress;
		Element AimAddress;

		unsigned int NumberTest = 0;

		unsigned int DEESF_6 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISFirstAddress)).MapActive(
				EmptyElement,
				SISAddress
			);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISNewAddress)).MapActive(
				EmptyElement,
				ZeroElement1
			);

			while (1) {
				GetEleOrder(ParaPair, 0) |= SISAddress;
				GetEleOrder(ParaPair, 1) |= LeastAddress;
				ElementEqualFunction(ParaPair, BoolState);
				if (GetBoolElement(BoolState)) {
					break;
				}
				GetEleOrder(ParaPair, 0) |= SISAddress;
				GetEleOrder(ParaPair, 1) |= Range;
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISGetUInt)).MapActive(
					ParaPair,
					EEAddress
				);
				GetEleOrder(ParaPair, 0) |= EEAddress;
				GetEleOrder(ParaPair, 1) |= LeastUInt;
				UIntLessFunction(ParaPair, BoolState);
				if (GetBoolElement(BoolState)) {
					GetEleOrder(ParaPair, 0) |= SISAddress;
					GetEleOrder(ParaPair, 1) &= EEAddress;
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISPutUInt)).MapActive(
						ParaPair,
						Range
					);
				}
				else {
					GetEleOrder(ParaPair, 0) |= EEAddress;
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, EESEnvironment);
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EEGetElement)).MapActive(
						ParaPair,
						ZeroElement
					);

					GetEleOrder(ParaPair, 0) |= BackAddress;
					GetEleOrder(ParaPair, 1) |= Range;
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISGetUInt)).MapActive(
						ParaPair,
						AimAddress
					);

					GetEleOrder(ParaPair, 0) |= AimAddress;
					GetEleOrder(ParaPair, 1) &= ZeroElement;
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EEPutElement)).MapActive(
						ParaPair,
						GetEleOrder(Range, EESEnvironment)
					);

					GetEleOrder(ParaPair, 0) |= SISAddress;
					GetEleOrder(ParaPair, 1) &= AimAddress;
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISPutUInt)).MapActive(
						ParaPair,
						Range
					);

					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EEReleaseAddress)).MapActive(
						EmptyElement,
						EEAddress
					);

					GetEleOrder(ParaPair, 0) |= BackAddress;
					GetEleOrder(ParaPair, 1) |= Range;
					GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSuccessAddress)).MapActive(
						ParaPair,
						ZeroElement1
					);

					SwapElementFunction(BackAddress, ZeroElement1);
				}

				GetEleOrder(ParaPair, 0) |= SISAddress;
				GetEleOrder(ParaPair, 1) |= Range;
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISSuccessAddress)).MapActive(
					ParaPair,
					ZeroElement1
				);

				SwapElementFunction(SISAddress, ZeroElement1);

				NumberTest++;
			}
		}
		catch (Element& ExcElement) {

		}

		return true;
	}

	Map DefragmentElementEnvironmentSearcher(&NullElementSet, &ElementEnvironmentSearcher, DefragmentElementEnvironmentSearcherFunction);

	bool RetainElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int OrderSize;

		Element* ElementPointer = &GetEleOrder(Range, EESSubEES);

		OrderSize = (*ElementPointer).Size / sizeof(Element);

		Element SubEESAddress;
		Element SISAddress;

		for (midI = 0; midI < OrderSize; midI++) {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(*ElementPointer, midI), SubEESMap), NewSubEESAddress)).MapActive(
				EmptyElement,
				SubEESAddress
			);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(*ElementPointer, midI), SubEESMap), FESubEESAddress)).MapActive(
				GetEleOrder(GetEleOrder(GetEleOrder(Range, EESSubEES), midI), SubEESEle),
				SubEESAddress
			);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(*ElementPointer, midI), SubEESMap), SubEESRetain)).MapActive(
				SubEESAddress,
				GetEleOrder(GetEleOrder(*ElementPointer, midI), SubEESEle)
			);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(*ElementPointer, midI), SubEESMap), ReleaseSubEESAddress)).MapActive(
				EmptyElement,
				SubEESAddress
			);
		}

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISNewAddress)).MapActive(
			EmptyElement,
			SISAddress
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISFEAddress)).MapActive(
			Range,
			SISAddress
		);
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISRetain)).MapActive(
			SISAddress,
			Range
		);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), EEMap), EERetain)).MapActive(
			SISAddress,
			GetEleOrder(Range, EESEnvironment)
		);

		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESGetMap), SISMap), SISReleaseAddress)).MapActive(
			EmptyElement,
			SISAddress
		);

		return true;
	}

	Map RetainElementEnvironmentSearcher(&NullElementSet, &ElementEnvironmentSearcher, RetainElementEnvironmentSearcherFunction);

	bool ReleaseElementEnvironmentSearcherFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < 7; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), midI));
		}
		
		for (midI = 0; midI < 1; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EESParameter), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EESParameter));

		for (midI = 0; midI < 2; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, EESGetMap), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, EESGetMap));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}
	
	Map ReleaseElementEnvironmentSearcher(&NullElementSet, &ElementEnvironmentSearcher, ReleaseElementEnvironmentSearcherFunction);

	bool SelectEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int PageSize, PageEnd, End;

		bool BoolState;

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));
		Element PageOrder;
		PageOrder |= GetEleOrder(GetEleOrder(Domain, 1), SISOrder);
		PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageEnd));
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISEnd));

		Element ComparePair;
		NewOrderedPairFunction(EmptyElement, ComparePair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ComparePair, 0) |= GetEleOrder(Domain, 0);

		unsigned int AddressEnd = PageEnd * PageSize + End;
		unsigned int AddressStart = 0;
		unsigned int midAddress, Address1, Address2;

		while (AddressStart < AddressEnd) {
			char CharTest = GetEleOrder(Domain, 0).KeySpace[0];
			midAddress = (AddressStart + AddressEnd) / 2;
			Address1 = midAddress / PageSize;
			Address2 = midAddress % PageSize;
			if (NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1), NullElementSet)) {
				BoolState = false;
				for (midI = midAddress - 1; midI >= AddressStart && midI != UINT_MAX; midI--) {
					Address1 = midI / PageSize;
					Address2 = midI % PageSize;
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1), NullElementSet)) {
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1);
						ElementEqualFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							ZeroElementFunction(EmptyElement, PageOrder);
							return true;
						}
						SuperIndexLessFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							AddressEnd = midI;
							BoolState = true;
							break;
						}
					}
				}
				if (BoolState) {
					continue;
				}
				for (midI = midAddress + 1; midI < AddressEnd; midI++) {
					Address1 = midI / PageSize;
					Address2 = midI % PageSize;
					if (!NullElementSetTest(GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1), NullElementSet)) {
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1);
						ElementEqualFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = midI;
							ZeroElementFunction(EmptyElement, PageOrder);
							return true;
						}
						SuperIndexLessFunction(ComparePair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							GetUIntElement(Range) = UINT_MAX;
							ZeroElementFunction(EmptyElement, PageOrder);
							return true;
						}
						else {
							AddressStart = midI + 1;
							BoolState = true;
							break;
						}
					}
				}
				if (BoolState == true) {
					continue;
				}
				GetUIntElement(Range) = UINT_MAX;
				return true;
			}
			else {
				GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(PageOrder, Address1), Address2 << 1);
				ElementEqualFunction(ComparePair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					GetUIntElement(Range) = midAddress;
					ZeroElementFunction(EmptyElement, PageOrder);
					return true;
				}
				SuperIndexLessFunction(ComparePair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					AddressEnd = midAddress;
				}
				else {
					AddressStart = midAddress + 1;
				}
			}
		}

		GetUIntElement(Range) = UINT_MAX;
		ZeroElementFunction(EmptyElement, PageOrder);
		return true;
	}

	Map SelectEES_SIS(&OrderedPairSet, &UIntSet, SelectEES_SISFunction);

	bool NextEES_SISFunction(Element& Domain, Element& Range)
	{
		UIntToSuperIndexFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISNextAddress), Range);
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISNextAddress))++;
		return true;
	}

	Map NextEES_SIS(&ElementEnvironmentSearcher, &NullElementSet, NextEES_SISFunction);

	bool LoginEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int PageSize, PageEnd, End, PageOrderEnd;

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));

		Element* PageOrder = &GetEleOrder(GetEleOrder(Domain, 1), SISOrder);

		PageOrderEnd = PageOrder->Size / sizeof(Element);
		PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageEnd));
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISEnd));

		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		Element SuperIndex;
		Element ParameterPair;
		NewOrderedPairFunction(EmptyElement, ParameterPair);

		unsigned int LEES_SISF_0 = __LINE__ + 1;
		
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESGetMap), SISMap), SISSelect)).MapActive(
				Domain, midUIntElement
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEES_SISF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& midException) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(midUIntElement) != UINT_MAX) {
			Element midException;
			NewException_ESMDefaultFunction(EmptyElement, midException);
			GetESMException(midException) = ExcESMLoginDuplicate;
			throw midException;
		}

		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(GetEleOrder(*PageOrder, PageEnd), (End << 1) | 0x1));

		unsigned int LEES_SISF_1 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESGetMap), SISMap), SISNext)).MapActive(
				GetEleOrder(Domain, 1), SuperIndex
			);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEES_SISF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& midException) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		CopyElementFunction(SuperIndex, Range);

		GetEleOrder(GetEleOrder(*PageOrder, PageEnd), End << 1) &= SuperIndex;

		unsigned int InsertedIdx = PageEnd * PageSize + End;
		unsigned int LazySize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISLazySize));

		End++;
		if (End == PageSize) {
			End = 0;
			PageEnd++;
			if (PageEnd == PageOrderEnd) {
				unsigned int Step = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISRetainSize));
				Element midEle;
				Element midUIntElement2;
				NewUIntElementFunction(EmptyElement, midUIntElement2);
				GetUIntElement(midUIntElement2) = Step + PageEnd;
				UIntNewElementOrderFunction(midUIntElement2, midEle);

				for (midI = 0; midI < PageEnd; midI++) {
					GetEleOrder(midEle, midI) &= GetEleOrder(*PageOrder, midI);
				}
				GetUIntElement(midUIntElement2) = PageSize << 1;
				for (midI; midI < PageEnd + Step; midI++) {
					UIntNewElementOrderFunction(midUIntElement2, GetEleOrder(midEle, midI));
				}
				ReleaseElementFunction(EmptyElement, midUIntElement2);

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, 1), SISOrder));
				GetEleOrder(GetEleOrder(Domain, 1), SISOrder) &= midEle;
			}
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter),SISParameter), SISPageEnd)) = PageEnd;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter),SISParameter), SISEnd)) = End;

		// Fast path: NextEES_SIS issues monotonically increasing SuperIndexes; when LazySize == 0
		// and PrevSI < CurSI, [0 .. InsertedIdx] is already strictly sorted in O(1), avoiding
		// the O(N) full-table bubble pass per object (~5.4e8 comparisons across 140 KBs).
		bool AlreadySorted = (InsertedIdx == 0 && LazySize == 0);
		if (!AlreadySorted && LazySize == 0 && InsertedIdx > 0) {
			Element& CurPages = GetEleOrder(GetEleOrder(Domain, 1), SISOrder);
			unsigned int PrevIdx = InsertedIdx - 1;
			Element& PrevSI = GetEleOrder(GetEleOrder(CurPages, PrevIdx / PageSize), (PrevIdx % PageSize) << 1);
			Element& CurSI = GetEleOrder(GetEleOrder(CurPages, InsertedIdx / PageSize), (InsertedIdx % PageSize) << 1);
			if (!NullElementSetTest(PrevSI, NullElementSet) && !NullElementSetTest(CurSI, NullElementSet)) {
				Element BoolE;
				NewBoolElementFunction(EmptyElement, BoolE);
				GetEleOrder(ParameterPair, 0) |= PrevSI;
				GetEleOrder(ParameterPair, 1) |= CurSI;
				SuperIndexLessFunction(ParameterPair, BoolE);
				AlreadySorted = GetBoolElement(BoolE);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
				ReleaseElementFunction(EmptyElement, BoolE);
			}
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParameterPair, 1));
		ReleaseElementFunction(EmptyElement, ParameterPair);
		ReleaseElementFunction(EmptyElement, midUIntElement);

		if (!AlreadySorted) {
			SortEES_SISFunction(EmptyElement, GetEleOrder(Domain, 1));
		}

		return true;
	}

	Map LoginEES_SIS(&OrderedPairSet, &NullElementSet, LoginEES_SISFunction);

	bool LogoutEES_SISFunction(Element& Domain, Element& Range)
	{
		Element AddressElement;
		NewUIntElementFunction(EmptyElement, AddressElement);

		unsigned int LEES_SISF_0 = __LINE__ + 1;
		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESGetMap), SISMap), SISSelect)).MapActive(
				Domain,
				AddressElement
			);
		}
		catch (Element ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEES_SISF_0;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		if (GetUIntElement(AddressElement) == UINT_MAX) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}

		unsigned int Address = GetUIntElement(AddressElement);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));

		unsigned int LEES_SISF_1 = __LINE__ + 1;
		try {
			ReleaseElementFunction(EmptyElement,
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), SISOrder),
					Address / PageSize),
					(Address % PageSize) << 1));
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				NewOrderedPairFunction(EmptyElement, ElementPair);
				NewUIntElementFunction(EmptyElement, GetEleOrder(ElementPair, 1));
				GetUIntElement(GetEleOrder(ElementPair, 1)) = LEES_SISF_1;
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}

		GetUIntElement(Range) = Address;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISLazySize))++;

		return true;
	}

	Map LogoutEES_SIS(&OrderedPairSet, &UIntSet, LogoutEES_SISFunction);

	bool SortEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int IndexEnd;
		unsigned int End, PageEnd;
		unsigned int PageSize;
		unsigned int OrderSize;

		unsigned int midAddressL;
		unsigned int midAddressNL;

		Element* PageOrder = &GetEleOrder(Range, SISOrder);
		OrderSize = (*PageOrder).Size / sizeof(Element);

		PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));

		PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageEnd));
		End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISEnd));
		IndexEnd = PageEnd * PageSize + End;
		if (IndexEnd <= 1) {
			return true;
		}

		Element ComparePair;
		NewOrderedPairFunction(EmptyElement, ComparePair);
		Element BoolState;
		NewBoolElementFunction(EmptyElement, BoolState);

		bool SwapState;

		for (midI = IndexEnd - 1; midI != 0; midI--) {
			midAddressL = midAddressNL = 0;
			SwapState = true;
			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1), NullElementSet)) {
					if (midAddressL != UINT_MAX) {
						GetEleOrder(ComparePair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1);
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1);
						UIntGreaterFunction(ComparePair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1));
							SwapState = false;
						}
					}
					midAddressL = midJ;
				}
				else {
					if (midAddressNL != UINT_MAX) {
						GetEleOrder(ComparePair, 0) |= GetEleOrder(GetEleOrder(*PageOrder, midAddressNL / PageSize), (midAddressNL % PageSize) << 1);
						GetEleOrder(ComparePair, 1) |= GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1);
						SuperIndexGreaterFunction(ComparePair, BoolState);
						if (GetBoolElement(BoolState)) {
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressNL / PageSize), (midAddressNL % PageSize) << 1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), (midJ % PageSize) << 1));
							SwapElementFunction(GetEleOrder(GetEleOrder(*PageOrder, midAddressL / PageSize), ((midAddressL % PageSize) << 1) | 0x1),
								GetEleOrder(GetEleOrder(*PageOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1));
							SwapState = false;
						}
					}
					midAddressNL = midJ;
				}
			}
			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortEES_SIS(&NullElementSet, &ElementEnvironmentSearcher, SortEES_SISFunction);

	bool DefragmentEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;

		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISEnd));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));
		unsigned int OrderSize = PageEnd * PageSize + End;

		bool SwapState;

		Element* EleOrder = &GetEleOrder(Range, SISOrder);

		for (midI = OrderSize - 1; midI != 0; midI--) {
			SwapState = false;
			for (midJ = 0; midJ < midI; midJ++) {
				if (NullElementSetTest(
					GetEleOrder(GetEleOrder(*EleOrder, midJ / PageSize), (midJ % PageSize) << 1), NullElementSet) &&
					!NullElementSetTest(
					GetEleOrder(GetEleOrder(*EleOrder, (midJ + 1) / PageSize), ((midJ + 1) % PageSize) << 1), NullElementSet)) {
					SwapElementFunction(
						GetEleOrder(GetEleOrder(*EleOrder, midJ / PageSize), (midJ % PageSize) << 1),
						GetEleOrder(GetEleOrder(*EleOrder, (midJ + 1) / PageSize), ((midJ + 1) % PageSize) << 1)
					);
					SwapElementFunction(
						GetEleOrder(GetEleOrder(*EleOrder, midJ / PageSize), ((midJ % PageSize) << 1) | 0x1),
						GetEleOrder(GetEleOrder(*EleOrder, (midJ + 1) / PageSize), (((midJ + 1) % PageSize) << 1) | 0x1)
					);
					SwapState = true;
				}
			}
			if (!SwapState) {
				break;
			}
		}

		return true;
	}

	Map DefragmentEES_SIS(&NullElementSet, &ElementEnvironmentSearcher, &DefragmentEES_SISFunction);

	bool GetSuperIndexEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SISOrder), Address / PageSize), (Address % PageSize) << 1);
		return true;
	}

	Map GetSuperIndexEES_SIS(&OrderedPairSet, &NullElementSet, GetSuperIndexEES_SISFunction);

	bool GetUIntEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SISOrder), Address / PageSize), ((Address % PageSize) << 1) | 0x1);
		return true;
	}

	Map GetUIntEES_SIS(&OrderedPairSet, &NullElementSet, GetUIntEES_SISFunction);

	bool ReadUIntEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), EESParameter), SISParameter), SISPageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), SISOrder), Address / PageSize), ((Address % PageSize) << 1) | 0x1);

		return true;
	}

	Map ReadUIntEES_SIS(&OrderedPairSet, &NullElementSet, ReadUIntEES_SISFunction);

	bool PutSuperIndexEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SISOrder), Address / PageSize), (Address % PageSize) << 1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutSuperIndexEES_SIS(&OrderedPairSet, &ElementEnvironmentSearcher, PutSuperIndexEES_SISFunction);

	bool PutUIntEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		GetEleOrder(GetEleOrder(GetEleOrder(
			Range, SISOrder), Address / PageSize), ((Address % PageSize) << 1) | 0x1) &= GetEleOrder(Domain, 1);
		return true;
	}

	Map PutUIntEES_SIS(&OrderedPairSet, &ElementEnvironmentSearcher, PutUIntEES_SISFunction);

	bool EES_SISGetLeastSuperIndexFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISPageSize));
		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISPageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISEnd));
		unsigned int LazySize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISLazySize));

		Element midUIntElement;
		NewUIntElementFunction(EmptyElement, midUIntElement);
		
		GetUIntElement(midUIntElement) = PageSize * PageEnd + End - LazySize;
		UIntToSuperIndexFunction(midUIntElement, Range);
		
		return true;
	}

	Map EES_SISGetLeastSuperIndex(&ElementEnvironmentSearcher, &NullElementSet, EES_SISGetLeastSuperIndexFunction);

	bool EES_SISRetainFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));

		unsigned int PageOrderSize = GetEleOrder(Range, SISOrder).Size / sizeof(Element);
		
		Element* OrderPointer = &GetEleOrder(Range, SISOrder);

		unsigned int PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageEnd));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISEnd));
		unsigned int LazyEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISLazySize));
		unsigned int OrderSize = PageEnd * PageSize + End;
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISRetainSize));

		unsigned int AimSize = GetUIntElement(Domain);
		unsigned int AimPageSize = (AimSize + RetainSize * PageSize - 1) / PageSize + 1;

		unsigned int NewLazySize;

		if (AimSize > OrderSize) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		else {
			for (midI = OrderSize - 1; midI >= AimSize && midI != UINT_MAX; midI--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), (midI % PageSize) << 1), NullElementSet)) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), (midI % PageSize) << 1));
				}
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), ((midI % PageSize) << 1) | 0x1), NullElementSet)) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), ((midI % PageSize) << 1) | 0x1));
				}
			}
			NewLazySize = 0;
			for (midI; midI != UINT_MAX; midI--) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), (midI % PageSize) << 1), NullElementSet)) {
					NewLazySize++;
				}
			}
		}

		if (AimPageSize < PageOrderSize) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = AimPageSize;
			Element midEleOrder;
			UIntNewElementOrderFunction(UIntElement, midEleOrder);
			for (midI = 0; midI < AimPageSize; midI++) {
				GetEleOrder(midEleOrder, midI) &= GetEleOrder(GetEleOrder(Range, SISOrder), midI);
			}
			for (midI; midI < PageOrderSize; midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SISOrder), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SISOrder));
			GetEleOrder(Range, SISOrder) &= midEleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageEnd)) = GetUIntElement(Domain) / PageSize;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISEnd)) = GetUIntElement(Domain) % PageSize;

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISLazySize)) = NewLazySize;

		return true;
	}

	Map EES_SISRetain(&UIntSet, &ElementEnvironmentSearcher, EES_SISRetainFunction);

	bool EES_SISAddressNextFunction(Element& Domain, Element& Range)
	{
		UIntSuccessorFunction(GetEleOrder(Domain, 0), Range);
		return true;
	}

	Map EES_SISAddressNext(&OrderedPairSet, &UIntSet, EES_SISAddressNextFunction);

	bool EES_SISFEAddressFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISPageEnd))
			* GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISPageSize))
			+ GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISEnd))
			- GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, EESParameter), SISParameter), SISLazySize));
		return true;
	}

	Map EES_SISFEAddress(&ElementEnvironmentSearcher, &UIntSet, EES_SISFEAddressFunction);

	bool ReleaseEES_SISFunction(Element& Domain, Element& Range)
	{
		unsigned int PageOrderSize = GetEleOrder(Range, SISOrder).Size / sizeof(Element);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, EESParameter), SISParameter), SISPageSize));

		unsigned int End = PageOrderSize * PageSize;

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), (midI % PageSize) << 1), NullElementSet)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), (midI % PageSize) << 1));
			}
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), ((midI % PageSize) << 1) | 0x1), NullElementSet)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SISOrder), midI / PageSize), ((midI % PageSize) << 1) | 0x1));
			}
		}

		for (midI = 0; midI < PageOrderSize; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SISOrder), midI));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SISOrder));

		return true;
	}

	Map ReleaseEES_SIS(&NullElementSet, &ElementEnvironmentSearcher, ReleaseEES_SISFunction);

	bool SuperIndexDictionariesTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
				if (!SuperIndexSetTest(GetEleOrder(Ele, midI), SuperIndexSet)) {
					return false;
				}
			}
			return true;
		}

		return false;
	}

	Set SuperIndexDictionaries(EmptyElement, SuperIndexDictionariesTest);

	bool NewSuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		UIntNewElementOrderFunction(Domain, Range);

		return true;
	}

	Map NewSuperIndexDictionaries(&UIntSet, &NullElementSet, NewSuperIndexDictionariesFunction);

	bool SetSuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 0))), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 0))));

		return true;
	}

	Map SetSuperIndexDictionaries(&OrderedPairSet, &SuperIndexDictionaries, SetSuperIndexDictionariesFunction);

	bool GetSuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		CopyElementFunction(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 0))), Range);

		return true;
	}

	Map GetSuperIndexDictionaries(&OrderedPairSet, &NullElementSet, GetSuperIndexDictionariesFunction);

	bool ReleaseSuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSuperIndexDictionaries(&NullElementSet, &SuperIndexDictionaries, ReleaseSuperIndexDictionariesFunction);

	namespace Code_Test {
		bool EESTotalTestFunction(Element& Domain, Element& Range)
		{
			unsigned int midI;

			Element BoolElement;
			Element UIntElement;

			NewBoolElementFunction(EmptyElement, BoolElement);
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element EESElement;

			Element ParameterPair;
			NewOrderedPairFunction(EmptyElement, ParameterPair);
			Element ParameterOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParameterOrder);

			Element SubEESSuperIndex;
			Element SubEESSuperIndex8Bit;

			NewElementEnvironmentFunction(EmptyElement, GetEleOrder(ParameterPair, 0));
			ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParameterPair, 1));

			NewElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			PutEESEnvironmentFunction(ParameterPair, EESElement);

			Element ZeroElement;
			Element SubEESElement;

			NewLexOrderEESDefaultParameterFunction(EmptyElement, ZeroElement);
			NewLexOrderEESFunction(ZeroElement, SubEESElement);

			GetUIntElement(UIntElement) = 1;
			UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);
			CopyElementFunction(SubEESSuperIndex, GetEleOrder(ParameterOrder, 0));
			GetEleOrder(ParameterOrder, 1) &= SubEESElement;
			LoginLexOrderEESMapSetFunction(EmptyElement, GetEleOrder(ParameterOrder, 2));

			LoginSubEESEESFunction(ParameterOrder, EESElement);

			New8BitSearcherFunction(EmptyElement, SubEESElement);

			GetUIntElement(UIntElement) = 2;
			UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex8Bit);
			CopyElementFunction(SubEESSuperIndex8Bit, GetEleOrder(ParameterOrder, 0));
			GetEleOrder(ParameterOrder, 1) &= SubEESElement;
			LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ParameterOrder, 2));

			LoginSubEESEESFunction(ParameterOrder, EESElement);

			Element NameTemplate;
			GetUIntElement(UIntElement) = 7;
			ResizeElementFunction(UIntElement, NameTemplate);

			NameTemplate.KeySpace[0] = 'N';
			NameTemplate.KeySpace[1] = 'a';
			NameTemplate.KeySpace[2] = 'm';
			NameTemplate.KeySpace[3] = 'e';
			NameTemplate.KeySpace[4] = '0';
			NameTemplate.KeySpace[5] = '0';
			NameTemplate.KeySpace[6] = '\0';

			Element _8BitTemplate;
			New8BitElementFunction(EmptyElement, _8BitTemplate);

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex;
			GetEleOrder(ParameterPair, 1) |= NameTemplate;

			for (midI = 0; midI < 100; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI / 10;
				NameTemplate.KeySpace[5] = '0' + midI % 10;

				LoginElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			NameTemplate.KeySpace[5] = '0';
			for (midI = 0; midI < 10; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI;

				LogoutElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			for (midI = 0; midI < 10; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI;

				LoginElementEnvironmentSearcherFunction(ParameterPair, EESElement);

				SortElementEnvironmentSearcherFunction(EmptyElement, EESElement);
			}

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex8Bit;
			GetEleOrder(ParameterPair, 1) |= _8BitTemplate;
			for (midI = 1; midI < 11; midI++) {
				Get8BitElement(_8BitTemplate) = midI;

				LoginElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex8Bit;
			GetEleOrder(ParameterPair, 1) |= _8BitTemplate;
			for (midI = 1; midI < 11; midI += 2) {
				Get8BitElement(_8BitTemplate) = midI;

				LogoutElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			SortElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			DefragmentElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			RetainElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			NameTemplate.KeySpace[4] = '0' + 0;
			NameTemplate.KeySpace[5] = '0' + 0;
			GetEleOrder(ParameterOrder, 0) |= SubEESSuperIndex;
			GetEleOrder(ParameterOrder, 1) |= NameTemplate;
			GetEleOrder(ParameterOrder, 2) |= EESElement;
			GetElementEnvironmentSearcherFunction(ParameterOrder, ZeroElement);

			NewUIntElementFunction(EmptyElement, ZeroElement);
			GetUIntElement(ZeroElement) = 100;

			GetEleOrder(ParameterOrder, 2) &= ZeroElement;
			PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

			GetEleOrder(ParameterOrder, 2) |= EESElement;
			GetElementEnvironmentSearcherFunction(ParameterOrder, ZeroElement);

			unsigned int UIntTest = GetUIntElement(ZeroElement);

			ReleaseElementFunction(EmptyElement, ZeroElement);
		
			Get8BitElement(_8BitTemplate) = 2;
			GetEleOrder(ParameterOrder, 0) |= SubEESSuperIndex8Bit;
			GetEleOrder(ParameterOrder, 1) |= _8BitTemplate;
			GetEleOrder(ParameterOrder, 2) |= EESElement;
			GetElementEnvironmentSearcherFunction(ParameterOrder, ZeroElement);

			NewUIntElementFunction(EmptyElement, ZeroElement);
			GetUIntElement(ZeroElement) = 100;

			GetEleOrder(ParameterOrder, 2) &= ZeroElement;
			PutElementEnvironmentSearcherFunction(ParameterOrder, EESElement);

			GetEleOrder(ParameterOrder, 2) |= EESElement;
			GetElementEnvironmentSearcherFunction(ParameterOrder, ZeroElement);

			UIntTest = GetUIntElement(ZeroElement);

			ReleaseElementFunction(EmptyElement, ZeroElement);

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex;
			GetEleOrder(ParameterPair, 1) |= NameTemplate;
			for (midI = 0; midI < 100; midI++) {
				NameTemplate.KeySpace[4] = '0' + midI / 10;
				NameTemplate.KeySpace[5] = '0' + midI % 10;

				LogoutElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex8Bit;
			GetEleOrder(ParameterPair, 1) |= _8BitTemplate;
			for (midI = 2; midI < 11; midI += 2) {
				Get8BitElement(_8BitTemplate) = midI;

				LogoutElementEnvironmentSearcherFunction(ParameterPair, EESElement);
			}

			Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(EESElement, SISOrder), 105 / 16), (105 % 16) << 1);

			SortElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			RetainElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex;
			GetEleOrder(ParameterPair, 1) |= EESElement;
			LogoutSubEESEESFunction(ParameterPair, ZeroElement);

			ReleaseLexOrderEESFunction(EmptyElement, ZeroElement);

			GetEleOrder(ParameterPair, 0) |= SubEESSuperIndex8Bit;
			GetEleOrder(ParameterPair, 1) |= EESElement;
			LogoutSubEESEESFunction(ParameterPair, ZeroElement);

			Release8BitSearcherFunction(EmptyElement, ZeroElement);

			GetEESEnvironmentFunction(EESElement, ZeroElement);

			ReleaseElementEnvironmentFunction(EmptyElement, ZeroElement);

			ReleaseElementEnvironmentSearcherFunction(EmptyElement, EESElement);
			
			return true;
		}

		Map EESTotalTest(&NullElementSet, &NullElementSet, EESTotalTestFunction);
	}

	// ===== 语境槽操作（A 方案）=====
	// 为什么需要：脚本 .pi 的每一行是 `名字 类型 槽号 生命周期 语境`。槽号
	// 是该语境（SuperIndex）内部的项地址，语境本身由 EES 的 SubEES 表
	// （SuperIndex → 子检索器）解析。过去两者之间没有显式联系：SubEES 表
	// 只用来判"这个语境登不登录"，槽号在编译期被彻底忽略（参数只按名字
	// 建项），于是 `One UInt 1` 与 `MoodCode UInt 1` 落到同一个项上互相
	// 覆盖（实测 One 读到 33、FigOut 读到 33，正确值是 1）。
	// 这一组操作把"语境 → 子检索器 → 槽"的对应在构建期显式确定下来。
	static bool ContextSubEESLookup(Element& EES, Element& ContextSI, Element** OutSub)
	{
		*OutSub = nullptr;
		Element& SubOrder = GetEleOrder(EES, EESSubEES);
		if (!ElementOrderSetTest(SubOrder, ElementOrderSet) || SubOrder.KeySpace == nullptr) {
			return false;
		}
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element Bool;
		NewBoolElementFunction(EmptyElement, Bool);
		unsigned int N = GetEleOrderSize(SubOrder);
		bool Hit = false;
		for (unsigned int I = 0; I < N; I++) {
			Element& Entry = GetEleOrder(SubOrder, I);
			if (Entry.KeySpace == nullptr || GetEleOrderSize(Entry) <= SubEESEle) continue;
			GetEleOrder(Pair, 0) |= ContextSI;
			GetEleOrder(Pair, 1) |= GetEleOrder(Entry, SubEESSuperIndex);
			ElementEqualFunction(Pair, Bool);
			if (GetBoolElement(Bool)) {
				*OutSub = &GetEleOrder(Entry, SubEESEle);
				Hit = true;
				break;
			}
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Bool);
		return Hit;
	}

	bool SelectContextSubEESFunction(Element& Domain, Element& Range)
	{
		using namespace ContextSlot_Struct;
		using namespace EES_Base_Struct;
		Element* Sub = nullptr;
		if (GetEleOrderSize(Domain) <= CS_Slot) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		if (!ContextSubEESLookup(GetEleOrder(Domain, CS_EES),
			GetEleOrder(Domain, CS_ContextSI), &Sub) || Sub == nullptr) {
			// 语境未登记：调用方必须先登录（LoginSubEESEES），
			// 否则这里没有"槽对应哪个检索器"可言。
			throw Element(ExceptionCode::SelectFailException, nullptr);
		}
		Range.KeySpace = (char*)Sub;
		Range.Size = sizeof(Element);
		return true;
	}

	Map SelectContextSubEES(&ElementOrderSet, &NullElementSet, SelectContextSubEESFunction);

	bool ReadContextSlotCapacityFunction(Element& Domain, Element& Range)
	{
		using namespace ContextSlot_Struct;
		using namespace SuperIndexSubEES_Struct;
		Element* Sub = nullptr;
		if (!ContextSubEESLookup(GetEleOrder(Domain, CS_EES),
			GetEleOrder(Domain, CS_ContextSI), &Sub) || Sub == nullptr) {
			GetUIntElement(Range) = 0;
			return true;
		}
		// 槽容量 = 子检索器的项区容量（每页 PageSize 项 × 页数）。
		unsigned int PageSize = 0, End = 0;
		unsigned int PgCnt = GetEleOrderSize(GetEleOrder(*Sub, SEES_SI_Order));
		Element& Prm = GetEleOrder(*Sub, SEES_SI_Parameter);
		if (GetEleOrderSize(Prm) > SEES_SI_End) {
			PageSize = GetUIntElement(GetEleOrder(Prm, SEES_SI_PageSize));
			End = GetUIntElement(GetEleOrder(Prm, SEES_SI_End));
		}
		GetUIntElement(Range) = PageSize == 0 ? 0 : (unsigned int)(End * PgCnt);
		return true;
	}

	Map ReadContextSlotCapacity(&ElementOrderSet, &NullElementSet, ReadContextSlotCapacityFunction);

	bool TestContextSlotOccupiedFunction(Element& Domain, Element& Range)
	{
		using namespace ContextSlot_Struct;
		using namespace SuperIndexSubEES_Struct;
		Element* Sub = nullptr;
		GetBoolElement(Range) = false;
		if (!ContextSubEESLookup(GetEleOrder(Domain, CS_EES),
			GetEleOrder(Domain, CS_ContextSI), &Sub) || Sub == nullptr) {
			return true;
		}
		unsigned int Slot = GetUIntElement(GetEleOrder(Domain, CS_Slot));
		unsigned int PageSize = 0;
		Element& Prm = GetEleOrder(*Sub, SEES_SI_Parameter);
		if (GetEleOrderSize(Prm) > SEES_SI_End) {
			PageSize = GetUIntElement(GetEleOrder(Prm, SEES_SI_PageSize));
		}
		if (PageSize == 0) return true;
		Element& Order = GetEleOrder(*Sub, SEES_SI_Order);
		if (Slot / PageSize >= GetEleOrderSize(Order)) return true;
		Element& Page = GetEleOrder(Order, Slot / PageSize);
		if (Page.KeySpace == nullptr || (Slot % PageSize) * 3 >= GetEleOrderSize(Page)) return true;
		Element& Info = GetEleOrder(Page, (Slot % PageSize) * 3);
		GetBoolElement(Range) = !NullElementSetTest(Info, NullElementSet);
		return true;
	}

	Map TestContextSlotOccupied(&ElementOrderSet, &BoolSet, TestContextSlotOccupiedFunction);

	// Read the value stored at a context slot.
	bool ReadContextSlotFunction(Element& Domain, Element& Range)
	{
		using namespace ContextSlot_Struct;
		using namespace SuperIndexSubEES_Struct;
		Element* Sub = nullptr;
		if (!ContextSubEESLookup(GetEleOrder(Domain, CS_EES),
			GetEleOrder(Domain, CS_ContextSI), &Sub) || Sub == nullptr) {
			throw Element(ExceptionCode::SelectFailException, nullptr);
		}
		Element& Mgr = *Sub;
		Element& MgrMap = GetEleOrder(Mgr, SubEESMap);
		Element& SlotE = GetEleOrder(Domain, CS_Slot);
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element Addr;
		NewUIntElementFunction(EmptyElement, Addr);
		Element Miss;
		NewBoolElementFunction(EmptyElement, Miss);
		GetEleOrder(Pair, 0) |= SlotE;
		GetEleOrder(Pair, 1) |= GetEleOrder(Mgr, SubEESEle);
		GetMapElement(GetEleOrder(MgrMap, SubEESSelect)).MapActive(Pair, Addr);
		GetEleOrder(Pair, 0) |= Addr;
		GetMapElement(GetEleOrder(MgrMap, SubEESOutTest)).MapActive(Pair, Miss);
		bool Empty = GetBoolElement(Miss);
		if (!Empty) {
			GetMapElement(GetEleOrder(MgrMap, SubEESReadInf)).MapActive(Pair, Range);
		}
		GetMapElement(GetEleOrder(MgrMap, ReleaseSubEESAddress)).MapActive(EmptyElement, Addr);
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Addr);
		ReleaseElementFunction(EmptyElement, Miss);
		if (Empty) throw Element(ExceptionCode::OrderOut, nullptr);
		return true;
	}

	Map ReadContextSlot(&ElementOrderSet, &NullElementSet, ReadContextSlotFunction);

	// Enumerate occupied slots of one context as {UInt slot, name}.
	bool ListContextSlotsFunction(Element& Domain, Element& Range)
	{
		using namespace ContextSlot_Struct;
		using namespace SuperIndexSubEES_Struct;
		Element U0;
		NewUIntElementFunction(EmptyElement, U0);
		GetUIntElement(U0) = 0;
		UIntNewElementOrderFunction(U0, Range);
		Element* Sub = nullptr;
		if (!ContextSubEESLookup(GetEleOrder(Domain, CS_EES),
			GetEleOrder(Domain, CS_ContextSI), &Sub) || Sub == nullptr) {
			ReleaseElementFunction(EmptyElement, U0);
			return true;
		}
		Element& Mgr = *Sub;
		Element& MgrMap = GetEleOrder(Mgr, SubEESMap);
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element Cur;
		NewUIntElementFunction(EmptyElement, Cur);
		Element Next;
		NewUIntElementFunction(EmptyElement, Next);
		Element NameE;
		GetMapElement(GetEleOrder(MgrMap, FirstSubEESAddress)).MapActive(EmptyElement, Cur);
		unsigned int Count = 0, Guard = 0;
		while (GetUIntElement(Cur) != UINT_MAX && Guard++ < 65536) {
			Count++;
			GetMapElement(GetEleOrder(MgrMap, NextSubEESAddress)).MapActive(EmptyElement, Next);
			GetUIntElement(Cur) = GetUIntElement(Next);
		}
		Element Num;
		NewUIntElementFunction(EmptyElement, Num);
		GetUIntElement(Num) = Count;
		ReleaseElementFunction(EmptyElement, Range);
		UIntNewElementOrderFunction(Num, Range);
		GetMapElement(GetEleOrder(MgrMap, FirstSubEESAddress)).MapActive(EmptyElement, Cur);
		unsigned int Idx = 0;
		Guard = 0;
		while (GetUIntElement(Cur) != UINT_MAX && Idx < Count && Guard++ < 65536) {
			Element Row;
			Element Two;
			NewUIntElementFunction(EmptyElement, Two);
			GetUIntElement(Two) = 2;
			UIntNewElementOrderFunction(Two, Row);
			ReleaseElementFunction(EmptyElement, Two);
			Element SlotE;
			NewUIntElementFunction(EmptyElement, SlotE);
			GetUIntElement(SlotE) = GetUIntElement(Cur);
			GetEleOrder(Row, 0) &= SlotE;
			GetEleOrder(Pair, 0) |= Cur;
			GetEleOrder(Pair, 1) |= GetEleOrder(Mgr, SubEESEle);
			GetMapElement(GetEleOrder(MgrMap, SubEESReadInf)).MapActive(Pair, NameE);
			GetEleOrder(Row, 1) = NameE;
			ZeroElementFunction(EmptyElement, NameE);
			GetEleOrder(Range, Idx) &= Row;
			Idx++;
			GetMapElement(GetEleOrder(MgrMap, NextSubEESAddress)).MapActive(EmptyElement, Next);
			GetUIntElement(Cur) = GetUIntElement(Next);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Cur);
		ReleaseElementFunction(EmptyElement, Next);
		ReleaseElementFunction(EmptyElement, Num);
		ReleaseElementFunction(EmptyElement, U0);
		return true;
	}

	Map ListContextSlots(&ElementOrderSet, &NullElementSet, ListContextSlotsFunction);
}