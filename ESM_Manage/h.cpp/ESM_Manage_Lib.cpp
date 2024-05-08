#include"ESM_Manage_Lib.h"

namespace Q_A {
	Element ESM_Lib_Manage(0, nullptr);

	constexpr auto LibElementNumber = 300;

	bool NewESMLibOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_Manage.Size != 0) {
			return true;
		}

		ESM_Lib_Manage.Size = sizeof(Element) * LibElementNumber;
		ESM_Lib_Manage.KeySpace = new char[ESM_Lib_Manage.Size];
		if (ESM_Lib_Manage.KeySpace == nullptr) {
			return false;
		}

		constexpr auto ElementSize = sizeof(Element);
		constexpr auto SetSize = sizeof(Set);
		constexpr auto MapSize = sizeof(Map);

		unsigned int StartLine = __LINE__ + 1;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ActiveMapExecute;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ActiveMapSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ArrayIndexPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ArraySet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BelongToCharOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolAnd;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolMatrixSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolNot;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolOr;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolUIntPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&BoolXOR;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CapitalAlphabetANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CareElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CarePointer;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CBlankCharacterANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CBoundaryCharacterANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CharNext;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CharSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CharZero;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ClearFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CloseFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CMDGetLine;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CMDPutLine;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CodeBaseInterpreter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CodeBaseInterpreterParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ConstExpressionAssigning;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ConstExpressionDomainAssigning;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&COperationANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CopyElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CopyOrderedPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CopySetElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CreateMapThread;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CutStreamByRange;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CutStreamByRangeOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CutStreamByRanges;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&CutStreamByRangesOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DecimalCharANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DecimalCharToInt;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeleteMapThread;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeteminingStateEdgeSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeteminingStateHead;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeteminingStateNoteSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DoubleMatrixSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DoublePairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DoubleSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DoubleVectorSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementEqual;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementOrderIndexPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementOrderInterpreter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementSetPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&EmptyElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ESM_Lib_Manage;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ESM_Lib_NameOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ESMManageOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ExpressionDomainQuote;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ExpressionIndexPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ExpressionSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&FILETIMEFourOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&FILETIMESet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&FourOperationANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&FreeNewLibESMOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&FstreamSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetADomainEleMapActiveOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetARangeEleMapActiveOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetArraySection;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetCharFromFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetDeteminingStateEdgeExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetElementFromFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetElementPointer;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetExpressionRange;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetExpressionValue;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetFstreamSeekG;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetFstreamSeekP;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetMapThreadTime;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetPairFirstElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetPairSecoundElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetPointerS;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetRandomZeroUIntInBoolMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetSetParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetStreamFromFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetSubExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&HeadPopElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&InitializeCodeBase;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&IntSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&IntSuccessor;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&IntZero;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&JumpDeteminingState;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&LowercaseAlphabetANSISet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderActive;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderActiveTestParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderIfJump;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderIndexPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderJump;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapActiveOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&MapSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewActiveMap;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewBaseFileAddressElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewBoolMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewDeteminingStateEdge;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewDeteminingStateHead;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewDoubleMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewESMLibNameOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewESMLibOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewOrderedPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewUIntElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NextCodeBase;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NullElementSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NullSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&OpenFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&OpenFstreamByPara;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&OpenFstreamParameterPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&OrderedPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PairInSetPairParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PairInSetPairTest;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PermutationDeviceParameterSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PointerSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PointerSSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PointerSUIntPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PushElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutADomainEleMapActiveOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutARangeEleMapActiveOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutArraySection;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutCharToFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutElementToFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutExpressionRange;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutExpressionRangeQuote;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutPairFirstElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutPairSecoundElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutPointerS;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutStreamToFstream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&PutSubExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&RandomByProbabilityDistributionDescriptionPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&RandomPopElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&RandomUniformRealInRange;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseCodeBaseMapOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseDeteminingStateHead;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseESMLibOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseExpressionDomain;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseExpressionRange;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ReleaseLibNameOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ResizeElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ResumeMapThread;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SameInitialSubStream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetBelongElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteiningStateEdgeOperationMap;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateEdgeExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateEdgeTransmitElement;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateHeadFirstNode;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateHeadNodeOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateHeadStream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateNextState;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetDeteminingStateNoteByEdge;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetExpressionMap;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetFstreamSeekG;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetFstreamSeekP;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetInBoolMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetInBoolMatrixParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetOneInBoolMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetSetParameter;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SetZeroInBoolMatrix;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ShallowGetSubExpression;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StreamToString;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StringSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StringToStream;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexGE;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexGreater;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexLE;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexLess;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexToUInt;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuspendMapThread;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TailPopElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TranslateBoolToUInt;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoBoolPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoCharEqual;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoCharPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoIntAdd;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoIntDiv;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoIntMul;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoIntPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoIntSub;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoUIntPairSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&TwoUIntSymmetry;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntGetElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntOrderOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntPutElementOrder;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UniversalIndexPair;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UniversalSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UnsignedIntGE;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UnsignedIntGreater;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UnsignedIntLE;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UnsignedIntLess;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UnsignedIntOrderSet;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
		GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&WindowsAddress;

		return true;
	}

	Map NewESMLibOrder(&NullElementSet, &NullElementSet, NewESMLibOrderFunction);

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range)
	{
		return ReleaseElementFun(EmptyElement,ESM_Lib_Manage);
	}

	Map ReleaseESMLibOrder(&NullElementSet, &NullElementSet, ReleaseESMLibOrderFunction);

	Element ESM_Lib_NameOrder(0, nullptr);

	bool NewESMLibNameOrderFunction(Element& Domain, Element& Range)
	{
		if (ESM_Lib_NameOrder.Size != 0) {
			return true;
		}
		ESM_Lib_NameOrder.Size = sizeof(Element) * LibElementNumber;
		ESM_Lib_NameOrder.KeySpace = new char[ESM_Lib_NameOrder.Size];
		if (ESM_Lib_NameOrder.KeySpace == nullptr) {
			return false;
		}

		unsigned int StartLine = __LINE__ + 1;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ActiveMapExecute";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ActiveMapSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ArrayIndexPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ArraySet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BelongToCharOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolAnd";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolMatrixSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolNot";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolOr";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolUIntPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"BoolXOR";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CapitalAlphabetANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CareElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CarePointer";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CBlankCharacterANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CBoundaryCharacterANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CharNext";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CharSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CharZero";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ClearFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CloseFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CMDGetLine";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CMDPutLine";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CodeBaseInterpreter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CodeBaseInterpreterParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ConstExpressionAssigning";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */30;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[30];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ConstExpressionDomainAssigning";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"COperationANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CopyElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CopyOrderedPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CopySetElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CreateMapThread";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CutStreamByRange";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CutStreamByRangeOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CutStreamByRanges";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"CutStreamByRangesOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DecimalCharANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DecimalCharToInt";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DeleteMapThread";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DeteminingStateEdgeSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DeteminingStateHead";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DeteminingStateNoteSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DoubleMatrixSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DoublePairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DoubleSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"DoubleVectorSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ElementEqual";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ElementOrderIndexPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ElementOrderInterpreter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ElementOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ElementSetPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"EmptyElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ESM_Lib_Manage";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ESM_Lib_NameOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ESMManageOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ExpressionDomainQuote";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ExpressionIndexPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ExpressionSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"FILETIMEFourOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"FILETIMESet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"FourOperationANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"FreeNewLibESMOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"FstreamSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetADomainEleMapActiveOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetARangeEleMapActiveOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetArraySection";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetCharFromFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetDeteminingStateEdgeExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetElementFromFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetElementPointer";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetExpressionRange";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetExpressionValue";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetFstreamSeekG";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetFstreamSeekP";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetMapThreadTime";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetPairFirstElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetPairSecoundElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetPointerS";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetRandomZeroUIntInBoolMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetSetParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetStreamFromFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"GetSubExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"HeadPopElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"InitializeCodeBase";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"IntSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"IntSuccessor";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"IntZero";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"JumpDeteminingState";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"LowercaseAlphabetANSISet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderActive";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */33;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[33];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderActiveTestParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderIfJump";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderIndexPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderJump";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapActiveOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"MapSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewActiveMap";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewBaseFileAddressElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewBoolMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewDeteminingStateEdge";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewDeteminingStateHead";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewDoubleMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewESMLibNameOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewESMLibOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewOrderedPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NewUIntElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NextCodeBase";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NullElementSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"NullSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"OpenFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"OpenFstreamByPara";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"OpenFstreamParameterPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"OrderedPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PairInSetPairParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PairInSetPairTest";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PermutationDeviceParameterSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PointerSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PointerSSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PointerSUIntPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PushElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutADomainEleMapActiveOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutARangeEleMapActiveOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutArraySection";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutCharToFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutElementToFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutExpressionRange";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutExpressionRangeQuote";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutPairFirstElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutPairSecoundElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutPointerS";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutStreamToFstream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"PutSubExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */46;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[46];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"RandomByProbabilityDistributionDescriptionPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"RandomPopElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"RandomUniformRealInRange";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseCodeBaseMapOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseDeteminingStateHead";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseESMLibOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseExpressionDomain";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseExpressionRange";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ReleaseLibNameOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ResizeElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ResumeMapThread";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SameInitialSubStream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetBelongElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */33;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[33];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteiningStateEdgeOperationMap";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateEdgeExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */37;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[37];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateEdgeTransmitElement";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */31;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[31];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateHeadFirstNode";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */31;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[31];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateHeadNodeOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateHeadStream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateNextState";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetDeteminingStateNoteByEdge";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetExpressionMap";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetFstreamSeekG";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetFstreamSeekP";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetInBoolMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetInBoolMatrixParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetOneInBoolMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetSetParameter";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SetZeroInBoolMatrix";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"ShallowGetSubExpression";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"StreamToString";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"StringSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"StringToStream";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuperIndexGE";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuperIndexGreater";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuperIndexLE";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuperIndexLess";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuperIndexToUInt";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"SuspendMapThread";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TailPopElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TranslateBoolToUInt";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoBoolPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoCharEqual";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoCharPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoIntAdd";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoIntDiv";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoIntMul";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoIntPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoIntSub";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoUIntPairSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"TwoUIntSymmetry";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UIntGetElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UIntOrderOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UIntPutElementOrder";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UIntSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UniversalIndexPair";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UniversalSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UnsignedIntGE";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UnsignedIntGreater";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UnsignedIntLE";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UnsignedIntLess";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"UnsignedIntOrderSet";
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
		if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
			return false;
		}
		GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = (char*)"WindowsAddress";


		return true;
	}

	Map NewESMLibNameOrder(&NullElementSet, &NullElementSet, NewESMLibNameOrderFunction);

	bool ReleaseLibNameOrderFunction(Element& Domain, Element& Range)
	{
		for (unsigned int midI = 0; midI < LibElementNumber; midI++) {
			delete[] GetEleOrder(ESM_Lib_NameOrder, midI).KeySpace;
		}
		return ReleaseElementFun(EmptyElement, ESM_Lib_NameOrder);
	}

	Map ReleaseLibNameOrder(&NullElementSet, &NullElementSet, ReleaseLibNameOrderFunction);

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(Domain) < LibElementNumber) {
			Range |= GetEleOrder(ESM_Lib_Manage, GetUIntElement(Domain));
			return true;
		}
		return false;
	}

	Map GetElementFromESMLib(&UIntSet, &NullElementSet, GetElementFromESMLibFunction);

	bool GetUIntFromESMLibFunction(Element& Domain, Element& Range)
	{
		Element StringPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
		Element BoolState(sizeof(bool), new char[sizeof(bool)]);

		GetEleOrder(StringPair, 0) |= Domain;

		unsigned int Index = LibElementNumber / 2;
		unsigned int Start = 0;
		unsigned int End = LibElementNumber;

		while (1) {
			GetEleOrder(StringPair, 1) |= GetEleOrder(ESM_Lib_NameOrder, Index);
			StreamLexicographicalOrderBeforeFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				End = Index;
				Index = Start + (End - Start) / 2;
				continue;
			}
			ElementEqualFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				GetUIntElement(Range) = Index;
				return true;
			}
			else {
				Start = Index + 1;
				if (Start > End) {
					return false;
				}
				Index = Start + (End - Start) / 2;
			}
		}
	}

	Map GetUIntFromESMLib(&UniversalSet, &UIntSet, GetUIntFromESMLibFunction);

	bool GetStreamNameFromESMLibFunction(Element& Domain, Element& Range)
	{
		return CopyElementFunction(GetEleOrder(ESM_Lib_NameOrder, GetUIntElement(Domain)), Range);
	}

	Map GetStreamNameFromESMLib(&UIntSet, &NullElementSet, &GetStreamNameFromESMLibFunction);
}