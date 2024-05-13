#include"ESM_Manage_Lib.h"

namespace Q_A {
	Element ESM_Lib_Manage(0, nullptr);

	constexpr auto LibElementNumber = 235;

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

		unsigned int StartLine = __LINE__ + 2;
		{
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ActiveMapExecute;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ActiveMapSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&AddSubEnvironment;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DefragmentElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeleteMapThread;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeleteSubEENodeFromEENode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&DeleteSubEESFromEES;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&EE_OrderTreeRoot;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&EEOrderTreeRootInitialize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementEnvironmentSearcherSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementEqual;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ElementNameToSuperIndexRQ;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ExpressionSuperIndexNode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ExpressionSuperIndexNodeToExpression;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetElementFromESMLib;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetStreamFromESMLib;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetStreamFromFstream;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetSubExpression;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&GetUIntFromESMLib;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&LexOrderEES;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&LexOrderEESSelect;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&LexOrderEESSort;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewElementEnvironmentSearcher;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewESMLibNameOrder;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewESMLibOrder;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewExpression;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewLexOrderEES;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewOrderedPair;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&NewSubElementEnvironmentSearcher;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SelectElementIndexInElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SelectElementIndexInSubElementEnvironment;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SortElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StreamLexicograhicalOrderBefore;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StreamToString;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StringSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&StringToStream;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SubElementEnvironmentSearcherSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SubElementEnvironmentSearcherToWhole;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexGE;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexGreater;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexLE;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexLess;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexToElementRQ;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuperIndexToUInt;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SuspendMapThread;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&SwapElement;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntGetQuoteElementOrder;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntOrderOrderSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntPutElementOrder;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntSet;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&UIntToSuperIndex;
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
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&WinFileGetExpressionStruct;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&WinFilePutExpressionStruct;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&ZeroElement;
		}
		return true;
	}

	Map NewESMLibOrder(&NullElementSet, &NullElementSet, NewESMLibOrderFunction);

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range)
	{
		return ReleaseElementFunction(EmptyElement,ESM_Lib_Manage);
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

		unsigned int StartLine = __LINE__ + 2;
		{
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"ActiveMapExecute");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"ActiveMapSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"AddSubEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"ArrayIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 8, (char*)"ArraySet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"BelongToCharOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"BoolAnd");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"BoolMatrixSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"BoolNot");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 6, (char*)"BoolOr");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"BoolSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"BoolUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"BoolXOR");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"CapitalAlphabetANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"CareElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"CarePointer");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"CBlankCharacterANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"CBoundaryCharacterANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 8, (char*)"CharNext");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"CharSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 8, (char*)"CharZero");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"ClearFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"CloseFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 10, (char*)"CMDGetLine");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 10, (char*)"CMDPutLine");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"CodeBaseInterpreter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 28, (char*)"CodeBaseInterpreterParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"ConstExpressionAssigning");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 30, (char*)"ConstExpressionDomainAssigning");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"COperationANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"CopyElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"CopyOrderedPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"CopySetElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"CreateMapThread");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"CutStreamByRange");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"CutStreamByRangeOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"CutStreamByRanges");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"CutStreamByRangesOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"DecimalCharANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"DecimalCharToInt");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"DefragmentElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"DeleteMapThread");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"DeleteSubEENodeFromEENode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"DeleteSubEESFromEES");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"DeteminingStateEdgeSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"DeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"DeteminingStateNoteSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"DoubleMatrixSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"DoublePairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"DoubleSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"DoubleVectorSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"EE_OrderTreeRoot");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"EEOrderTreeRootInitialize");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"ElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 29, (char*)"ElementEnvironmentSearcherSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"ElementEqual");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"ElementNameToSuperIndexRQ");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"ElementOrderIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 23, (char*)"ElementOrderInterpreter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"ElementOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"ElementSetPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"EmptyElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"ESM_Lib_Manage");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"ESM_Lib_NameOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"ESMManageOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"ExpressionDomainQuote");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"ExpressionIndexPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"ExpressionSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"ExpressionSuperIndexNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */36;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[36];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 36, (char*)"ExpressionSuperIndexNodeToExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"FILETIMEFourOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"FILETIMESet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"FourOperationANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"FreeNewLibESMOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 10, (char*)"FstreamSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 27, (char*)"GetADomainEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"GetARangeEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"GetArraySection");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"GetCharFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"GetDeteminingStateEdgeExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"GetElementFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"GetElementFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"GetElementPointer");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"GetExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"GetExpressionValue");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"GetFstreamSeekG");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"GetFstreamSeekP");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"GetMapThreadTime");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"GetPairFirstElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"GetPairSecoundElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"GetPointerS");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 29, (char*)"GetRandomZeroUIntInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"GetSetParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"GetStreamFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"GetStreamFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"GetSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"GetUIntFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"HeadPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"InitializeCodeBase");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 6, (char*)"IntSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"IntSuccessor");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"IntZero");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"JumpDeteminingState");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"LexOrderEES");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"LexOrderEESSelect");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"LexOrderEESSort");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"LowercaseAlphabetANSISet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"MapActiveOrderActive");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 33, (char*)"MapActiveOrderActiveTestParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"MapActiveOrderIfJump");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"MapActiveOrderIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"MapActiveOrderJump");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"MapActiveOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 6, (char*)"MapSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"NewActiveMap");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"NewBaseFileAddressElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"NewBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"NewDeteminingStateEdge");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"NewDeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"NewDoubleMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 25, (char*)"NewElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 29, (char*)"NewElementEnvironmentSearcher");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"NewESMLibNameOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"NewESMLibOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"NewExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"NewLexOrderEES");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"NewOrderedPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"NewSubElementEnvironmentSearcher");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"NewUIntElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"NextCodeBase");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"NullElementSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"NullSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"OpenFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"OpenFstreamByPara");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"OpenFstreamParameterPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"OrderedPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"PairInSetPairParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"PairInSetPairTest");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 29, (char*)"PermutationDeviceParameterSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 10, (char*)"PointerSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"PointerSSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"PointerSUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"PushElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 27, (char*)"PutADomainEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"PutARangeEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"PutArraySection");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"PutCharToFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"PutElementToFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"PutExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 23, (char*)"PutExpressionRangeQuote");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"PutPairFirstElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"PutPairSecoundElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"PutPointerS");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"PutStreamToFstream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"PutSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */46;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[46];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 46, (char*)"RandomByProbabilityDistributionDescriptionPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"RandomPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"RandomUniformRealInRange");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 23, (char*)"ReleaseCodeBaseMapOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"ReleaseDeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"ReleaseElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"ReleaseESMLibOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"ReleaseExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 23, (char*)"ReleaseExpressionDomain");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 22, (char*)"ReleaseExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"ReleaseLibNameOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"ResizeElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"ResumeMapThread");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 20, (char*)"SameInitialSubStream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */38;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[38];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 38, (char*)"SelectElementIndexInElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */41;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[41];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 41, (char*)"SelectElementIndexInSubElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"SetBelongElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 33, (char*)"SetDeteiningStateEdgeOperationMap");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"SetDeteminingStateEdgeExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */37;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[37];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 37, (char*)"SetDeteminingStateEdgeTransmitElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */31;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[31];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 31, (char*)"SetDeteminingStateHeadFirstNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */31;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[31];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 31, (char*)"SetDeteminingStateHeadNodeOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 28, (char*)"SetDeteminingStateHeadStream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 27, (char*)"SetDeteminingStateNextState");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 28, (char*)"SetDeteminingStateNoteByEdge");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"SetExpressionMap");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"SetFstreamSeekG");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"SetFstreamSeekP");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"SetInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"SetInBoolMatrixParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"SetOneInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"SetPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */6;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[6];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 6, (char*)"SetSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"SetSetParameter");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"SetZeroInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 23, (char*)"ShallowGetSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"SortElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"StreamLexicographicalOrderBefore");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"StreamToString");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"StringSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"StringToStream");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 32, (char*)"SubElementEnvironmentSearcherSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */36;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[36];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 36, (char*)"SubElementEnvironmentSearcherToWhole");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"SuperIndexGE");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"SuperIndexGreater");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"SuperIndexLE");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"SuperIndexLess");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 21, (char*)"SuperIndexToElementRQ");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"SuperIndexToUInt");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"SuspendMapThread");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"SwapElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"TailPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"TranslateBoolToUInt");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"TwoBoolPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"TwoCharEqual");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"TwoCharPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"TwoIntAdd");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"TwoIntDiv");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"TwoIntMul");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"TwoIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 9, (char*)"TwoIntSub");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"TwoUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"TwoUIntSymmetry");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"UIntGetElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 24, (char*)"UIntGetQuoteElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 17, (char*)"UIntOrderOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"UIntPutElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 7, (char*)"UIntSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 16, (char*)"UIntToSuperIndex");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"UniversalIndexPair");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 12, (char*)"UniversalSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"UnsignedIntGE");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 18, (char*)"UnsignedIntGreater");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 13, (char*)"UnsignedIntLE");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 15, (char*)"UnsignedIntLess");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 19, (char*)"UnsignedIntOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 14, (char*)"WindowsAddress");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"WinFileGetExpressionStruct");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 26, (char*)"WinFilePutExpressionStruct");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 11, (char*)"ZeroElement");
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, 8, (char*)"ESM_Base");

		}

		return true;
	}

	Map NewESMLibNameOrder(&NullElementSet, &NullElementSet, NewESMLibNameOrderFunction);

	bool ReleaseLibNameOrderFunction(Element& Domain, Element& Range)
	{
		for (unsigned int midI = 0; midI < LibElementNumber; midI++) {
			delete[] GetEleOrder(ESM_Lib_NameOrder, midI).KeySpace;
		}
		return ReleaseElementFunction(EmptyElement, ESM_Lib_NameOrder);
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