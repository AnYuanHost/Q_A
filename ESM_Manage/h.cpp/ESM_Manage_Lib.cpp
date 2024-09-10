#include"ESM_Manage_Lib.h"

namespace Q_A {
	Element ESM_Lib_Manage(0, nullptr);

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

		{
			GetEleOrder(ESM_Lib_Manage, 0).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 0).KeySpace = (char*)&ActiveMapExecute;
			GetEleOrder(ESM_Lib_Manage, 1).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 1).KeySpace = (char*)&ActiveMapSet;
			GetEleOrder(ESM_Lib_Manage, 2).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 2).KeySpace = (char*)&AddSubEnvironment;
			GetEleOrder(ESM_Lib_Manage, 3).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 3).KeySpace = (char*)&ArrayIndexPairSet;
			GetEleOrder(ESM_Lib_Manage, 4).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 4).KeySpace = (char*)&ArraySet;
			GetEleOrder(ESM_Lib_Manage, 5).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 5).KeySpace = (char*)&BelongToCharOrderSet;
			GetEleOrder(ESM_Lib_Manage, 6).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 6).KeySpace = (char*)&BoolAnd;
			GetEleOrder(ESM_Lib_Manage, 7).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 7).KeySpace = (char*)&BoolMatrixSet;
			GetEleOrder(ESM_Lib_Manage, 8).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 8).KeySpace = (char*)&BoolNot;
			GetEleOrder(ESM_Lib_Manage, 9).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 9).KeySpace = (char*)&BoolOr;
			GetEleOrder(ESM_Lib_Manage, 10).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 10).KeySpace = (char*)&BoolSet;
			GetEleOrder(ESM_Lib_Manage, 11).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 11).KeySpace = (char*)&BoolUIntPairSet;
			GetEleOrder(ESM_Lib_Manage, 12).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 12).KeySpace = (char*)&BoolXOR;
			GetEleOrder(ESM_Lib_Manage, 13).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 13).KeySpace = (char*)&CBlankCharacterANSISet;
			GetEleOrder(ESM_Lib_Manage, 14).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 14).KeySpace = (char*)&CBoundaryCharacterANSISet;
			GetEleOrder(ESM_Lib_Manage, 15).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 15).KeySpace = (char*)&CMDGetLine;
			GetEleOrder(ESM_Lib_Manage, 16).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 16).KeySpace = (char*)&CMDPutLine;
			GetEleOrder(ESM_Lib_Manage, 17).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 17).KeySpace = (char*)&COperationANSISet;
			GetEleOrder(ESM_Lib_Manage, 18).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 18).KeySpace = (char*)&CapitalAlphabetANSISet;
			GetEleOrder(ESM_Lib_Manage, 19).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 19).KeySpace = (char*)&CareElement;
			GetEleOrder(ESM_Lib_Manage, 20).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 20).KeySpace = (char*)&CarePointer;
			GetEleOrder(ESM_Lib_Manage, 21).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 21).KeySpace = (char*)&CharNext;
			GetEleOrder(ESM_Lib_Manage, 22).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 22).KeySpace = (char*)&CharSet;
			GetEleOrder(ESM_Lib_Manage, 23).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 23).KeySpace = (char*)&CharZero;
			GetEleOrder(ESM_Lib_Manage, 24).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 24).KeySpace = (char*)&ClearFstream;
			GetEleOrder(ESM_Lib_Manage, 25).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 25).KeySpace = (char*)&CloseFstream;
			GetEleOrder(ESM_Lib_Manage, 26).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 26).KeySpace = (char*)&CodeBaseInterpreter;
			GetEleOrder(ESM_Lib_Manage, 27).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 27).KeySpace = (char*)&CodeBaseInterpreterParameter;
			GetEleOrder(ESM_Lib_Manage, 28).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 28).KeySpace = (char*)&ConstExpressionAssigning;
			GetEleOrder(ESM_Lib_Manage, 29).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 29).KeySpace = (char*)&ConstExpressionDomainAssigning;
			GetEleOrder(ESM_Lib_Manage, 30).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 30).KeySpace = (char*)&CopyElement;
			GetEleOrder(ESM_Lib_Manage, 31).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 31).KeySpace = (char*)&CopyOrderedPair;
			GetEleOrder(ESM_Lib_Manage, 32).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 32).KeySpace = (char*)&CopySetElement;
			GetEleOrder(ESM_Lib_Manage, 33).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 33).KeySpace = (char*)&CreateMapThread;
			GetEleOrder(ESM_Lib_Manage, 34).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 34).KeySpace = (char*)&CutStreamByRange;
			GetEleOrder(ESM_Lib_Manage, 35).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 35).KeySpace = (char*)&CutStreamByRangeOrder;
			GetEleOrder(ESM_Lib_Manage, 36).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 36).KeySpace = (char*)&CutStreamByRanges;
			GetEleOrder(ESM_Lib_Manage, 37).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 37).KeySpace = (char*)&CutStreamByRangesOrder;
			GetEleOrder(ESM_Lib_Manage, 38).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 38).KeySpace = (char*)&DecimalCharANSISet;
			GetEleOrder(ESM_Lib_Manage, 39).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 39).KeySpace = (char*)&DecimalCharToInt;
			GetEleOrder(ESM_Lib_Manage, 40).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 40).KeySpace = (char*)&DefragmentElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 41).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 41).KeySpace = (char*)&DeleteMapThread;
			GetEleOrder(ESM_Lib_Manage, 42).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 42).KeySpace = (char*)&DeleteSubEENodeFromEENode;
			GetEleOrder(ESM_Lib_Manage, 43).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 43).KeySpace = (char*)&DeleteSubEESFromEES;
			GetEleOrder(ESM_Lib_Manage, 44).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 44).KeySpace = (char*)&DeteminingStateEdgeSet;
			GetEleOrder(ESM_Lib_Manage, 45).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 45).KeySpace = (char*)&DeteminingStateHead;
			GetEleOrder(ESM_Lib_Manage, 46).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 46).KeySpace = (char*)&DeteminingStateNoteSet;
			GetEleOrder(ESM_Lib_Manage, 47).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 47).KeySpace = (char*)&DoubleMatrixSet;
			GetEleOrder(ESM_Lib_Manage, 48).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 48).KeySpace = (char*)&DoublePairSet;
			GetEleOrder(ESM_Lib_Manage, 49).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 49).KeySpace = (char*)&DoubleSet;
			GetEleOrder(ESM_Lib_Manage, 50).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 50).KeySpace = (char*)&DoubleVectorSet;
			GetEleOrder(ESM_Lib_Manage, 51).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 51).KeySpace = (char*)&EEOrderTreeRootInitialize;
			GetEleOrder(ESM_Lib_Manage, 52).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, 52).KeySpace = (char*)&EE_OrderTreeRoot;
			GetEleOrder(ESM_Lib_Manage, 53).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 53).KeySpace = (char*)&ESMManageOrder;
			GetEleOrder(ESM_Lib_Manage, 54).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, 54).KeySpace = (char*)&ESM_Lib_Manage;
			GetEleOrder(ESM_Lib_Manage, 55).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, 55).KeySpace = (char*)&ESM_Lib_NameOrder;
			GetEleOrder(ESM_Lib_Manage, 56).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 56).KeySpace = (char*)&ElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 57).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 57).KeySpace = (char*)&ElementEnvironmentSearcherSet;
			GetEleOrder(ESM_Lib_Manage, 58).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 58).KeySpace = (char*)&ElementEqual;
			GetEleOrder(ESM_Lib_Manage, 59).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 59).KeySpace = (char*)&ElementNameToSuperIndexRQ;
			GetEleOrder(ESM_Lib_Manage, 60).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 60).KeySpace = (char*)&ElementOrderIndexPairSet;
			GetEleOrder(ESM_Lib_Manage, 61).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 61).KeySpace = (char*)&ElementOrderInterpreter;
			GetEleOrder(ESM_Lib_Manage, 62).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 62).KeySpace = (char*)&ElementOrderSet;
			GetEleOrder(ESM_Lib_Manage, 63).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 63).KeySpace = (char*)&ElementSetPair;
			GetEleOrder(ESM_Lib_Manage, 64).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, 64).KeySpace = (char*)&EmptyElement;
			GetEleOrder(ESM_Lib_Manage, 65).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 65).KeySpace = (char*)&ExpressionDomainQuote;
			GetEleOrder(ESM_Lib_Manage, 66).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 66).KeySpace = (char*)&ExpressionIndexPair;
			GetEleOrder(ESM_Lib_Manage, 67).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 67).KeySpace = (char*)&ExpressionParameterization;
			GetEleOrder(ESM_Lib_Manage, 68).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 68).KeySpace = (char*)&ExpressionSet;
			GetEleOrder(ESM_Lib_Manage, 69).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 69).KeySpace = (char*)&ExpressionStreamNode;
			GetEleOrder(ESM_Lib_Manage, 70).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 70).KeySpace = (char*)&ExpressionStreamNodeToSuperIndexNode;
			GetEleOrder(ESM_Lib_Manage, 71).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 71).KeySpace = (char*)&ExpressionSuperIndexNode;
			GetEleOrder(ESM_Lib_Manage, 72).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 72).KeySpace = (char*)&ExpressionSuperIndexNodeToExpression;
			GetEleOrder(ESM_Lib_Manage, 73).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 73).KeySpace = (char*)&FILETIMEFourOrderSet;
			GetEleOrder(ESM_Lib_Manage, 74).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 74).KeySpace = (char*)&FILETIMESet;
			GetEleOrder(ESM_Lib_Manage, 75).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 75).KeySpace = (char*)&FourOperationANSISet;
			GetEleOrder(ESM_Lib_Manage, 76).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 76).KeySpace = (char*)&FreeNewLibESMOrder;
			GetEleOrder(ESM_Lib_Manage, 77).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 77).KeySpace = (char*)&FstreamSet;
			GetEleOrder(ESM_Lib_Manage, 78).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 78).KeySpace = (char*)&GetADomainEleMapActiveOrder;
			GetEleOrder(ESM_Lib_Manage, 79).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 79).KeySpace = (char*)&GetARangeEleMapActiveOrder;
			GetEleOrder(ESM_Lib_Manage, 80).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 80).KeySpace = (char*)&GetArraySection;
			GetEleOrder(ESM_Lib_Manage, 81).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 81).KeySpace = (char*)&GetCharFromFstream;
			GetEleOrder(ESM_Lib_Manage, 82).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 82).KeySpace = (char*)&GetDeteminingStateEdgeExpression;
			GetEleOrder(ESM_Lib_Manage, 83).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 83).KeySpace = (char*)&GetElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 84).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 84).KeySpace = (char*)&GetElementFromESMLib;
			GetEleOrder(ESM_Lib_Manage, 85).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 85).KeySpace = (char*)&GetElementFromFstream;
			GetEleOrder(ESM_Lib_Manage, 86).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 86).KeySpace = (char*)&GetElementPointer;
			GetEleOrder(ESM_Lib_Manage, 87).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 87).KeySpace = (char*)&GetExpressionRange;
			GetEleOrder(ESM_Lib_Manage, 88).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 88).KeySpace = (char*)&GetExpressionValue;
			GetEleOrder(ESM_Lib_Manage, 89).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 89).KeySpace = (char*)&GetFstreamSeekG;
			GetEleOrder(ESM_Lib_Manage, 90).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 90).KeySpace = (char*)&GetFstreamSeekP;
			GetEleOrder(ESM_Lib_Manage, 91).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 91).KeySpace = (char*)&GetMapThreadTime;
			GetEleOrder(ESM_Lib_Manage, 92).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 92).KeySpace = (char*)&GetPairFirstElement;
			GetEleOrder(ESM_Lib_Manage, 93).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 93).KeySpace = (char*)&GetPairSecoundElement;
			GetEleOrder(ESM_Lib_Manage, 94).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 94).KeySpace = (char*)&GetPointerS;
			GetEleOrder(ESM_Lib_Manage, 95).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 95).KeySpace = (char*)&GetRandomZeroUIntInBoolMatrix;
			GetEleOrder(ESM_Lib_Manage, 96).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 96).KeySpace = (char*)&GetSetParameter;
			GetEleOrder(ESM_Lib_Manage, 97).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 97).KeySpace = (char*)&GetStreamFromFstream;
			GetEleOrder(ESM_Lib_Manage, 98).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 98).KeySpace = (char*)&GetStreamNameFromESMLib;
			GetEleOrder(ESM_Lib_Manage, 99).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 99).KeySpace = (char*)&GetSubExpression;
			GetEleOrder(ESM_Lib_Manage, 100).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 100).KeySpace = (char*)&GetUIntFromESMLib;
			GetEleOrder(ESM_Lib_Manage, 101).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 101).KeySpace = (char*)&HeadPopElementOrder;
			GetEleOrder(ESM_Lib_Manage, 102).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 102).KeySpace = (char*)&InitializeCodeBase;
			GetEleOrder(ESM_Lib_Manage, 103).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 103).KeySpace = (char*)&IntSet;
			GetEleOrder(ESM_Lib_Manage, 104).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 104).KeySpace = (char*)&IntSuccessor;
			GetEleOrder(ESM_Lib_Manage, 105).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 105).KeySpace = (char*)&IntZero;
			GetEleOrder(ESM_Lib_Manage, 106).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 106).KeySpace = (char*)&JumpDeteminingState;
			GetEleOrder(ESM_Lib_Manage, 107).Size =	/*       */ElementSize;
			GetEleOrder(ESM_Lib_Manage, 107).KeySpace = (char*)&LexOrderEES;
			GetEleOrder(ESM_Lib_Manage, 108).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 108).KeySpace = (char*)&LexOrderEESSelect;
			GetEleOrder(ESM_Lib_Manage, 109).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 109).KeySpace = (char*)&DefragmentLexOrderEES;
			GetEleOrder(ESM_Lib_Manage, 110).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 110).KeySpace = (char*)&LoginElementIndexInElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, 111).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 111).KeySpace = (char*)&LoginElementIndexInElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, 112).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 112).KeySpace = (char*)&LowercaseAlphabetANSISet;
			GetEleOrder(ESM_Lib_Manage, 113).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 113).KeySpace = (char*)&MapActiveOrderActive;
			GetEleOrder(ESM_Lib_Manage, 114).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 114).KeySpace = (char*)&MapActiveOrderActiveTestParameter;
			GetEleOrder(ESM_Lib_Manage, 115).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 115).KeySpace = (char*)&MapActiveOrderIfJump;
			GetEleOrder(ESM_Lib_Manage, 116).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 116).KeySpace = (char*)&MapActiveOrderIndexPairSet;
			GetEleOrder(ESM_Lib_Manage, 117).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 117).KeySpace = (char*)&MapActiveOrderJump;
			GetEleOrder(ESM_Lib_Manage, 118).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 118).KeySpace = (char*)&MapActiveOrderSet;
			GetEleOrder(ESM_Lib_Manage, 119).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 119).KeySpace = (char*)&MapSet;
			GetEleOrder(ESM_Lib_Manage, 120).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 120).KeySpace = (char*)&NewActiveMap;
			GetEleOrder(ESM_Lib_Manage, 121).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 121).KeySpace = (char*)&NewBaseFileAddressElement;
			GetEleOrder(ESM_Lib_Manage, 122).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 122).KeySpace = (char*)&NewBoolMatrix;
			GetEleOrder(ESM_Lib_Manage, 123).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 123).KeySpace = (char*)&NewDeteminingStateEdge;
			GetEleOrder(ESM_Lib_Manage, 124).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 124).KeySpace = (char*)&NewDeteminingStateHead;
			GetEleOrder(ESM_Lib_Manage, 125).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 125).KeySpace = (char*)&NewDoubleMatrix;
			GetEleOrder(ESM_Lib_Manage, 126).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 126).KeySpace = (char*)&NewESMLibNameOrder;
			GetEleOrder(ESM_Lib_Manage, 127).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 127).KeySpace = (char*)&NewESMLibOrder;
			GetEleOrder(ESM_Lib_Manage, 128).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 128).KeySpace = (char*)&NewElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 129).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 129).KeySpace = (char*)&NewElementEnvironmentSearcher;
			GetEleOrder(ESM_Lib_Manage, 130).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 130).KeySpace = (char*)&NewExpression;
			GetEleOrder(ESM_Lib_Manage, 131).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 131).KeySpace = (char*)&NewExpressionSuperIndexNode;
			GetEleOrder(ESM_Lib_Manage, 132).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 132).KeySpace = (char*)&NewFstream;
			GetEleOrder(ESM_Lib_Manage, 133).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 133).KeySpace = (char*)&NewLexOrderEES;
			GetEleOrder(ESM_Lib_Manage, 134).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 134).KeySpace = (char*)&NewOrderedPair;
			GetEleOrder(ESM_Lib_Manage, 135).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 135).KeySpace = (char*)&NewStandedTernaryFormInter;
			GetEleOrder(ESM_Lib_Manage, 136).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 136).KeySpace = (char*)&NewSubElementEnvironmentSearcher;
			GetEleOrder(ESM_Lib_Manage, 137).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 137).KeySpace = (char*)&NewUIntElement;
			GetEleOrder(ESM_Lib_Manage, 138).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 138).KeySpace = (char*)&UIntNewElementOrder;
			GetEleOrder(ESM_Lib_Manage, 139).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 139).KeySpace = (char*)&NextCodeBase;
			GetEleOrder(ESM_Lib_Manage, 140).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 140).KeySpace = (char*)&NullElementSet;
			GetEleOrder(ESM_Lib_Manage, 141).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 141).KeySpace = (char*)&NullSet;
			GetEleOrder(ESM_Lib_Manage, 142).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 142).KeySpace = (char*)&OpenFstream;
			GetEleOrder(ESM_Lib_Manage, 143).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 143).KeySpace = (char*)&OpenFstreamByPara;
			GetEleOrder(ESM_Lib_Manage, 144).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 144).KeySpace = (char*)&OpenFstreamParameterPair;
			GetEleOrder(ESM_Lib_Manage, 145).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 145).KeySpace = (char*)&OrderedPairSet;
			GetEleOrder(ESM_Lib_Manage, 146).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 146).KeySpace = (char*)&PairInSetPairParameter;
			GetEleOrder(ESM_Lib_Manage, 147).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 147).KeySpace = (char*)&PairInSetPairTest;
			GetEleOrder(ESM_Lib_Manage, 148).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 148).KeySpace = (char*)&PermutationDeviceParameterSet;
			GetEleOrder(ESM_Lib_Manage, 149).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 149).KeySpace = (char*)&PointerSSet;
			GetEleOrder(ESM_Lib_Manage, 150).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 150).KeySpace = (char*)&PointerSUIntPairSet;
			GetEleOrder(ESM_Lib_Manage, 151).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 151).KeySpace = (char*)&PointerSet;
			GetEleOrder(ESM_Lib_Manage, 152).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 152).KeySpace = (char*)&PushElementOrder;
			GetEleOrder(ESM_Lib_Manage, 153).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 153).KeySpace = (char*)&PutADomainEleMapActiveOrder;
			GetEleOrder(ESM_Lib_Manage, 154).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 154).KeySpace = (char*)&PutARangeEleMapActiveOrder;
			GetEleOrder(ESM_Lib_Manage, 155).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 155).KeySpace = (char*)&PutArraySection;
			GetEleOrder(ESM_Lib_Manage, 156).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 156).KeySpace = (char*)&PutCharToFstream;
			GetEleOrder(ESM_Lib_Manage, 157).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 157).KeySpace = (char*)&PutElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 158).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 158).KeySpace = (char*)&PutElementToFstream;
			GetEleOrder(ESM_Lib_Manage, 159).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 159).KeySpace = (char*)&PutExpressionRange;
			GetEleOrder(ESM_Lib_Manage, 160).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 160).KeySpace = (char*)&PutPairFirstElement;
			GetEleOrder(ESM_Lib_Manage, 161).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 161).KeySpace = (char*)&PutPairSecoundElement;
			GetEleOrder(ESM_Lib_Manage, 162).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 162).KeySpace = (char*)&PutPointerS;
			GetEleOrder(ESM_Lib_Manage, 163).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 163).KeySpace = (char*)&PutStreamToFstream;
			GetEleOrder(ESM_Lib_Manage, 164).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 164).KeySpace = (char*)&PutSubExpression;
			GetEleOrder(ESM_Lib_Manage, 165).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 165).KeySpace = (char*)&RandomByProbabilityDistributionDescriptionPair;
			GetEleOrder(ESM_Lib_Manage, 166).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 166).KeySpace = (char*)&RandomPopElementOrder;
			GetEleOrder(ESM_Lib_Manage, 167).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 167).KeySpace = (char*)&RandomUniformRealInRange;
			GetEleOrder(ESM_Lib_Manage, 168).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 168).KeySpace = (char*)&ReleaseCodeBaseMapOrder;
			GetEleOrder(ESM_Lib_Manage, 169).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 169).KeySpace = (char*)&ReleaseDeteminingStateHead;
			GetEleOrder(ESM_Lib_Manage, 170).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 170).KeySpace = (char*)&ReleaseESMLibOrder;
			GetEleOrder(ESM_Lib_Manage, 171).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 171).KeySpace = (char*)&ReleaseElement;
			GetEleOrder(ESM_Lib_Manage, 172).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 172).KeySpace = (char*)&ReleaseExpression;
			GetEleOrder(ESM_Lib_Manage, 173).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 173).KeySpace = (char*)&ReleaseExpressionDomain;
			GetEleOrder(ESM_Lib_Manage, 174).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 174).KeySpace = (char*)&ReleaseExpressionRange;
			GetEleOrder(ESM_Lib_Manage, 175).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 175).KeySpace = (char*)&ReleaseLibNameOrder;
			GetEleOrder(ESM_Lib_Manage, 176).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 176).KeySpace = (char*)&ResizeElement;
			GetEleOrder(ESM_Lib_Manage, 177).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 177).KeySpace = (char*)&ResumeMapThread;
			GetEleOrder(ESM_Lib_Manage, 178).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 178).KeySpace = (char*)&SameInitialSubStream;
			GetEleOrder(ESM_Lib_Manage, 179).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 179).KeySpace = (char*)&SelectElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, 180).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 180).KeySpace = (char*)&SelectElementIndexInElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, 181).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 181).KeySpace = (char*)&SelectElementIndexInSubElementEnvironment;
			GetEleOrder(ESM_Lib_Manage, 182).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 182).KeySpace = (char*)&SelectQuoteEESOrderInEENode;
			GetEleOrder(ESM_Lib_Manage, 183).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 183).KeySpace = (char*)&SelectSubEESFromEnvironment;
			GetEleOrder(ESM_Lib_Manage, 184).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 184).KeySpace = (char*)&SetBelongElement;
			GetEleOrder(ESM_Lib_Manage, 185).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 185).KeySpace = (char*)&SetDeteminingStateEdgeExpression;
			GetEleOrder(ESM_Lib_Manage, 186).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 186).KeySpace = (char*)&SetDeteminingStateEdgeOperationMap;
			GetEleOrder(ESM_Lib_Manage, 187).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 187).KeySpace = (char*)&SetDeteminingStateEdgeTransmitElement;
			GetEleOrder(ESM_Lib_Manage, 188).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 188).KeySpace = (char*)&SetDeteminingStateHeadFirstNode;
			GetEleOrder(ESM_Lib_Manage, 189).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 189).KeySpace = (char*)&SetDeteminingStateHeadNodeOrder;
			GetEleOrder(ESM_Lib_Manage, 190).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 190).KeySpace = (char*)&SetDeteminingStateHeadStream;
			GetEleOrder(ESM_Lib_Manage, 191).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 191).KeySpace = (char*)&SetDeteminingStateNextState;
			GetEleOrder(ESM_Lib_Manage, 192).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 192).KeySpace = (char*)&SetDeteminingStateNoteByEdge;
			GetEleOrder(ESM_Lib_Manage, 193).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 193).KeySpace = (char*)&SetExpressionMap;
			GetEleOrder(ESM_Lib_Manage, 194).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 194).KeySpace = (char*)&SetFstreamSeekG;
			GetEleOrder(ESM_Lib_Manage, 195).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 195).KeySpace = (char*)&SetFstreamSeekP;
			GetEleOrder(ESM_Lib_Manage, 196).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 196).KeySpace = (char*)&SetInBoolMatrix;
			GetEleOrder(ESM_Lib_Manage, 197).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 197).KeySpace = (char*)&SetInBoolMatrixParameter;
			GetEleOrder(ESM_Lib_Manage, 198).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 198).KeySpace = (char*)&SetOneInBoolMatrix;
			GetEleOrder(ESM_Lib_Manage, 199).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 199).KeySpace = (char*)&SetPair;
			GetEleOrder(ESM_Lib_Manage, 200).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 200).KeySpace = (char*)&SetSet;
			GetEleOrder(ESM_Lib_Manage, 201).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 201).KeySpace = (char*)&SetSetParameter;
			GetEleOrder(ESM_Lib_Manage, 202).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 202).KeySpace = (char*)&SetStandedTernaryFormEENode;
			GetEleOrder(ESM_Lib_Manage, 203).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 203).KeySpace = (char*)&SetStandedTernaryFormEESOrder;
			GetEleOrder(ESM_Lib_Manage, 204).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 204).KeySpace = (char*)&SetStandedTernaryFormSubEES;
			GetEleOrder(ESM_Lib_Manage, 205).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 205).KeySpace = (char*)&SetZeroInBoolMatrix;
			GetEleOrder(ESM_Lib_Manage, 206).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 206).KeySpace = (char*)&ShallowGetSubExpression;
			GetEleOrder(ESM_Lib_Manage, 207).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 207).KeySpace = (char*)&SortElementEnvironmentNode;
			GetEleOrder(ESM_Lib_Manage, 208).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 208).KeySpace = (char*)&StandedTernaryForm;
			GetEleOrder(ESM_Lib_Manage, 209).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 209).KeySpace = (char*)&StandedTernaryFormExecute;
			GetEleOrder(ESM_Lib_Manage, 210).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 210).KeySpace = (char*)&StandedTernaryFormInter;
			GetEleOrder(ESM_Lib_Manage, 211).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 211).KeySpace = (char*)&StreamLexicograhicalOrderBefore;
			GetEleOrder(ESM_Lib_Manage, 212).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 212).KeySpace = (char*)&StreamToString;
			GetEleOrder(ESM_Lib_Manage, 213).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 213).KeySpace = (char*)&StringPairOrderSelectSubEES;
			GetEleOrder(ESM_Lib_Manage, 214).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 214).KeySpace = (char*)&StringPairOrderSet;
			GetEleOrder(ESM_Lib_Manage, 215).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 215).KeySpace = (char*)&StringSet;
			GetEleOrder(ESM_Lib_Manage, 216).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 216).KeySpace = (char*)&StringToStream;
			GetEleOrder(ESM_Lib_Manage, 217).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 217).KeySpace = (char*)&SubElementEnvironmentSearcherSet;
			GetEleOrder(ESM_Lib_Manage, 218).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 218).KeySpace = (char*)&SubElementEnvironmentSearcherToWhole;
			GetEleOrder(ESM_Lib_Manage, 219).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 219).KeySpace = (char*)&SuperIndexGE;
			GetEleOrder(ESM_Lib_Manage, 220).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 220).KeySpace = (char*)&SuperIndexGreater;
			GetEleOrder(ESM_Lib_Manage, 221).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 221).KeySpace = (char*)&SuperIndexLE;
			GetEleOrder(ESM_Lib_Manage, 222).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 222).KeySpace = (char*)&SuperIndexLess;
			GetEleOrder(ESM_Lib_Manage, 223).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 223).KeySpace = (char*)&SuperIndexToElementRQ;
			GetEleOrder(ESM_Lib_Manage, 224).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 224).KeySpace = (char*)&SuperIndexToUInt;
			GetEleOrder(ESM_Lib_Manage, 225).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 225).KeySpace = (char*)&SuspendMapThread;
			GetEleOrder(ESM_Lib_Manage, 226).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 226).KeySpace = (char*)&SwapElement;
			GetEleOrder(ESM_Lib_Manage, 227).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 227).KeySpace = (char*)&TailPopElementOrder;
			GetEleOrder(ESM_Lib_Manage, 228).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 228).KeySpace = (char*)&TranslateBoolToUInt;
			GetEleOrder(ESM_Lib_Manage, 229).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 229).KeySpace = (char*)&TwoBoolPair;
			GetEleOrder(ESM_Lib_Manage, 230).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 230).KeySpace = (char*)&TwoCharEqual;
			GetEleOrder(ESM_Lib_Manage, 231).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 231).KeySpace = (char*)&TwoCharPairSet;
			GetEleOrder(ESM_Lib_Manage, 232).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 232).KeySpace = (char*)&TwoIntAdd;
			GetEleOrder(ESM_Lib_Manage, 233).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 233).KeySpace = (char*)&TwoIntDiv;
			GetEleOrder(ESM_Lib_Manage, 234).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 234).KeySpace = (char*)&TwoIntMul;
			GetEleOrder(ESM_Lib_Manage, 235).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 235).KeySpace = (char*)&TwoIntPairSet;
			GetEleOrder(ESM_Lib_Manage, 236).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 236).KeySpace = (char*)&TwoIntSub;
			GetEleOrder(ESM_Lib_Manage, 237).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 237).KeySpace = (char*)&TwoUIntPairSet;
			GetEleOrder(ESM_Lib_Manage, 238).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 238).KeySpace = (char*)&TwoUIntSymmetry;
			GetEleOrder(ESM_Lib_Manage, 239).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 239).KeySpace = (char*)&UIntGetElementOrder;
			GetEleOrder(ESM_Lib_Manage, 240).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 240).KeySpace = (char*)&UIntGetQuoteElementOrder;
			GetEleOrder(ESM_Lib_Manage, 241).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 241).KeySpace = (char*)&UIntOrderOrderSet;
			GetEleOrder(ESM_Lib_Manage, 242).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 242).KeySpace = (char*)&UIntPutElementOrder;
			GetEleOrder(ESM_Lib_Manage, 243).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 243).KeySpace = (char*)&UIntSet;
			GetEleOrder(ESM_Lib_Manage, 244).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 244).KeySpace = (char*)&UIntToSuperIndex;
			GetEleOrder(ESM_Lib_Manage, 245).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 245).KeySpace = (char*)&UniversalIndexPair;
			GetEleOrder(ESM_Lib_Manage, 246).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 246).KeySpace = (char*)&UniversalSet;
			GetEleOrder(ESM_Lib_Manage, 247).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 247).KeySpace = (char*)&UnsignedIntGE;
			GetEleOrder(ESM_Lib_Manage, 248).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 248).KeySpace = (char*)&UnsignedIntGreater;
			GetEleOrder(ESM_Lib_Manage, 249).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 249).KeySpace = (char*)&UnsignedIntLE;
			GetEleOrder(ESM_Lib_Manage, 250).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 250).KeySpace = (char*)&UnsignedIntLess;
			GetEleOrder(ESM_Lib_Manage, 251).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 251).KeySpace = (char*)&UnsignedIntOrderSet;
			GetEleOrder(ESM_Lib_Manage, 252).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 252).KeySpace = (char*)&WinFileGetAllString;
			GetEleOrder(ESM_Lib_Manage, 253).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 253).KeySpace = (char*)&WinFileGetExpressionStream;
			GetEleOrder(ESM_Lib_Manage, 254).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 254).KeySpace = (char*)&WinFileGetExpressionSuperIndex;
			GetEleOrder(ESM_Lib_Manage, 255).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 255).KeySpace = (char*)&WinFileGetSTFOrder;
			GetEleOrder(ESM_Lib_Manage, 256).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 256).KeySpace = (char*)&WinFileGetStandedTernaryForm;
			GetEleOrder(ESM_Lib_Manage, 257).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 257).KeySpace = (char*)&WinFileGetString;
			GetEleOrder(ESM_Lib_Manage, 258).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 258).KeySpace = (char*)&WinFileGetUInt;
			GetEleOrder(ESM_Lib_Manage, 259).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 259).KeySpace = (char*)&WinFilePutAllString;
			GetEleOrder(ESM_Lib_Manage, 260).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 260).KeySpace = (char*)&WinFilePutExpressionStream;
			GetEleOrder(ESM_Lib_Manage, 261).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 261).KeySpace = (char*)&WinFilePutExpressionSuperIndex;
			GetEleOrder(ESM_Lib_Manage, 262).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 262).KeySpace = (char*)&WinFilePutLine;
			GetEleOrder(ESM_Lib_Manage, 263).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 263).KeySpace = (char*)&WinFilePutSTFOrder;
			GetEleOrder(ESM_Lib_Manage, 264).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 264).KeySpace = (char*)&WinFilePutSpace;
			GetEleOrder(ESM_Lib_Manage, 265).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 265).KeySpace = (char*)&WinFilePutStandedTernaryForm;
			GetEleOrder(ESM_Lib_Manage, 266).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 266).KeySpace = (char*)&WinFilePutString;
			GetEleOrder(ESM_Lib_Manage, 267).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 267).KeySpace = (char*)&WinFilePutUInt;
			GetEleOrder(ESM_Lib_Manage, 268).Size =	/*       */SetSize;
			GetEleOrder(ESM_Lib_Manage, 268).KeySpace = (char*)&WindowsAddress;
			GetEleOrder(ESM_Lib_Manage, 269).Size =	/*       */MapSize;
			GetEleOrder(ESM_Lib_Manage, 269).KeySpace = (char*)&ZeroElement;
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

		{
			GetEleOrder(ESM_Lib_NameOrder, 0).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 0).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 0).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 0).KeySpace, 17, (char*)"ActiveMapExecute");
			GetEleOrder(ESM_Lib_NameOrder, 1).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 1).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 1).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 1).KeySpace, 13, (char*)"ActiveMapSet");
			GetEleOrder(ESM_Lib_NameOrder, 2).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 2).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 2).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 2).KeySpace, 18, (char*)"AddSubEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 3).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 3).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 3).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 3).KeySpace, 18, (char*)"ArrayIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 4).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, 4).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, 4).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 4).KeySpace, 9, (char*)"ArraySet");
			GetEleOrder(ESM_Lib_NameOrder, 5).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 5).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 5).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 5).KeySpace, 21, (char*)"BelongToCharOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 6).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 6).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 6).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 6).KeySpace, 8, (char*)"BoolAnd");
			GetEleOrder(ESM_Lib_NameOrder, 7).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 7).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 7).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 7).KeySpace, 14, (char*)"BoolMatrixSet");
			GetEleOrder(ESM_Lib_NameOrder, 8).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 8).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 8).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 8).KeySpace, 8, (char*)"BoolNot");
			GetEleOrder(ESM_Lib_NameOrder, 9).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, 9).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, 9).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 9).KeySpace, 7, (char*)"BoolOr");
			GetEleOrder(ESM_Lib_NameOrder, 10).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 10).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 10).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 10).KeySpace, 8, (char*)"BoolSet");
			GetEleOrder(ESM_Lib_NameOrder, 11).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 11).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 11).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 11).KeySpace, 16, (char*)"BoolUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 12).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 12).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 12).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 12).KeySpace, 8, (char*)"BoolXOR");
			GetEleOrder(ESM_Lib_NameOrder, 13).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 13).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 13).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 13).KeySpace, 23, (char*)"CBlankCharacterANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 14).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 14).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 14).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 14).KeySpace, 26, (char*)"CBoundaryCharacterANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 15).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, 15).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, 15).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 15).KeySpace, 11, (char*)"CMDGetLine");
			GetEleOrder(ESM_Lib_NameOrder, 16).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, 16).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, 16).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 16).KeySpace, 11, (char*)"CMDPutLine");
			GetEleOrder(ESM_Lib_NameOrder, 17).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 17).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 17).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 17).KeySpace, 18, (char*)"COperationANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 18).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 18).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 18).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 18).KeySpace, 23, (char*)"CapitalAlphabetANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 19).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 19).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 19).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 19).KeySpace, 12, (char*)"CareElement");
			GetEleOrder(ESM_Lib_NameOrder, 20).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 20).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 20).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 20).KeySpace, 12, (char*)"CarePointer");
			GetEleOrder(ESM_Lib_NameOrder, 21).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, 21).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, 21).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 21).KeySpace, 9, (char*)"CharNext");
			GetEleOrder(ESM_Lib_NameOrder, 22).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 22).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 22).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 22).KeySpace, 8, (char*)"CharSet");
			GetEleOrder(ESM_Lib_NameOrder, 23).Size = /*      */9;
			GetEleOrder(ESM_Lib_NameOrder, 23).KeySpace = new char[9];
			if (GetEleOrder(ESM_Lib_NameOrder, 23).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 23).KeySpace, 9, (char*)"CharZero");
			GetEleOrder(ESM_Lib_NameOrder, 24).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 24).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 24).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 24).KeySpace, 13, (char*)"ClearFstream");
			GetEleOrder(ESM_Lib_NameOrder, 25).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 25).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 25).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 25).KeySpace, 13, (char*)"CloseFstream");
			GetEleOrder(ESM_Lib_NameOrder, 26).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 26).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 26).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 26).KeySpace, 20, (char*)"CodeBaseInterpreter");
			GetEleOrder(ESM_Lib_NameOrder, 27).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, 27).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, 27).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 27).KeySpace, 29, (char*)"CodeBaseInterpreterParameter");
			GetEleOrder(ESM_Lib_NameOrder, 28).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 28).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 28).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 28).KeySpace, 25, (char*)"ConstExpressionAssigning");
			GetEleOrder(ESM_Lib_NameOrder, 29).Size = /*      */31;
			GetEleOrder(ESM_Lib_NameOrder, 29).KeySpace = new char[31];
			if (GetEleOrder(ESM_Lib_NameOrder, 29).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 29).KeySpace, 31, (char*)"ConstExpressionDomainAssigning");
			GetEleOrder(ESM_Lib_NameOrder, 30).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 30).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 30).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 30).KeySpace, 12, (char*)"CopyElement");
			GetEleOrder(ESM_Lib_NameOrder, 31).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 31).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 31).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 31).KeySpace, 16, (char*)"CopyOrderedPair");
			GetEleOrder(ESM_Lib_NameOrder, 32).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 32).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 32).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 32).KeySpace, 15, (char*)"CopySetElement");
			GetEleOrder(ESM_Lib_NameOrder, 33).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 33).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 33).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 33).KeySpace, 16, (char*)"CreateMapThread");
			GetEleOrder(ESM_Lib_NameOrder, 34).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 34).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 34).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 34).KeySpace, 17, (char*)"CutStreamByRange");
			GetEleOrder(ESM_Lib_NameOrder, 35).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 35).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 35).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 35).KeySpace, 22, (char*)"CutStreamByRangeOrder");
			GetEleOrder(ESM_Lib_NameOrder, 36).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 36).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 36).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 36).KeySpace, 18, (char*)"CutStreamByRanges");
			GetEleOrder(ESM_Lib_NameOrder, 37).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 37).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 37).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 37).KeySpace, 23, (char*)"CutStreamByRangesOrder");
			GetEleOrder(ESM_Lib_NameOrder, 38).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 38).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 38).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 38).KeySpace, 19, (char*)"DecimalCharANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 39).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 39).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 39).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 39).KeySpace, 17, (char*)"DecimalCharToInt");
			GetEleOrder(ESM_Lib_NameOrder, 40).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, 40).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, 40).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 40).KeySpace, 33, (char*)"DefragmentElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 41).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 41).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 41).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 41).KeySpace, 16, (char*)"DeleteMapThread");
			GetEleOrder(ESM_Lib_NameOrder, 42).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 42).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 42).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 42).KeySpace, 26, (char*)"DeleteSubEENodeFromEENode");
			GetEleOrder(ESM_Lib_NameOrder, 43).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 43).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 43).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 43).KeySpace, 20, (char*)"DeleteSubEESFromEES");
			GetEleOrder(ESM_Lib_NameOrder, 44).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 44).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 44).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 44).KeySpace, 23, (char*)"DeteminingStateEdgeSet");
			GetEleOrder(ESM_Lib_NameOrder, 45).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 45).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 45).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 45).KeySpace, 20, (char*)"DeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, 46).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 46).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 46).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 46).KeySpace, 23, (char*)"DeteminingStateNoteSet");
			GetEleOrder(ESM_Lib_NameOrder, 47).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 47).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 47).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 47).KeySpace, 16, (char*)"DoubleMatrixSet");
			GetEleOrder(ESM_Lib_NameOrder, 48).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 48).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 48).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 48).KeySpace, 14, (char*)"DoublePairSet");
			GetEleOrder(ESM_Lib_NameOrder, 49).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 49).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 49).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 49).KeySpace, 10, (char*)"DoubleSet");
			GetEleOrder(ESM_Lib_NameOrder, 50).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 50).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 50).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 50).KeySpace, 16, (char*)"DoubleVectorSet");
			GetEleOrder(ESM_Lib_NameOrder, 51).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 51).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 51).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 51).KeySpace, 26, (char*)"EEOrderTreeRootInitialize");
			GetEleOrder(ESM_Lib_NameOrder, 52).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 52).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 52).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 52).KeySpace, 17, (char*)"EE_OrderTreeRoot");
			GetEleOrder(ESM_Lib_NameOrder, 53).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 53).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 53).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 53).KeySpace, 15, (char*)"ESMManageOrder");
			GetEleOrder(ESM_Lib_NameOrder, 54).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 54).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 54).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 54).KeySpace, 15, (char*)"ESM_Lib_Manage");
			GetEleOrder(ESM_Lib_NameOrder, 55).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 55).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 55).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 55).KeySpace, 18, (char*)"ESM_Lib_NameOrder");
			GetEleOrder(ESM_Lib_NameOrder, 56).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 56).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 56).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 56).KeySpace, 23, (char*)"ElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 57).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, 57).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, 57).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 57).KeySpace, 30, (char*)"ElementEnvironmentSearcherSet");
			GetEleOrder(ESM_Lib_NameOrder, 58).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 58).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 58).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 58).KeySpace, 13, (char*)"ElementEqual");
			GetEleOrder(ESM_Lib_NameOrder, 59).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 59).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 59).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 59).KeySpace, 26, (char*)"ElementNameToSuperIndexRQ");
			GetEleOrder(ESM_Lib_NameOrder, 60).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 60).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 60).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 60).KeySpace, 25, (char*)"ElementOrderIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 61).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 61).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 61).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 61).KeySpace, 24, (char*)"ElementOrderInterpreter");
			GetEleOrder(ESM_Lib_NameOrder, 62).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 62).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 62).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 62).KeySpace, 16, (char*)"ElementOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 63).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 63).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 63).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 63).KeySpace, 15, (char*)"ElementSetPair");
			GetEleOrder(ESM_Lib_NameOrder, 64).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 64).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 64).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 64).KeySpace, 13, (char*)"EmptyElement");
			GetEleOrder(ESM_Lib_NameOrder, 65).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 65).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 65).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 65).KeySpace, 22, (char*)"ExpressionDomainQuote");
			GetEleOrder(ESM_Lib_NameOrder, 66).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 66).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 66).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 66).KeySpace, 20, (char*)"ExpressionIndexPair");
			GetEleOrder(ESM_Lib_NameOrder, 67).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 67).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 67).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 67).KeySpace, 27, (char*)"ExpressionParameterization");
			GetEleOrder(ESM_Lib_NameOrder, 68).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 68).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 68).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 68).KeySpace, 14, (char*)"ExpressionSet");
			GetEleOrder(ESM_Lib_NameOrder, 69).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 69).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 69).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 69).KeySpace, 21, (char*)"ExpressionStreamNode");
			GetEleOrder(ESM_Lib_NameOrder, 70).Size = /*      */37;
			GetEleOrder(ESM_Lib_NameOrder, 70).KeySpace = new char[37];
			if (GetEleOrder(ESM_Lib_NameOrder, 70).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 70).KeySpace, 37, (char*)"ExpressionStreamNodeToSuperIndexNode");
			GetEleOrder(ESM_Lib_NameOrder, 71).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 71).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 71).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 71).KeySpace, 25, (char*)"ExpressionSuperIndexNode");
			GetEleOrder(ESM_Lib_NameOrder, 72).Size = /*      */37;
			GetEleOrder(ESM_Lib_NameOrder, 72).KeySpace = new char[37];
			if (GetEleOrder(ESM_Lib_NameOrder, 72).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 72).KeySpace, 37, (char*)"ExpressionSuperIndexNodeToExpression");
			GetEleOrder(ESM_Lib_NameOrder, 73).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 73).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 73).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 73).KeySpace, 21, (char*)"FILETIMEFourOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 74).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 74).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 74).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 74).KeySpace, 12, (char*)"FILETIMESet");
			GetEleOrder(ESM_Lib_NameOrder, 75).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 75).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 75).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 75).KeySpace, 21, (char*)"FourOperationANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 76).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 76).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 76).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 76).KeySpace, 19, (char*)"FreeNewLibESMOrder");
			GetEleOrder(ESM_Lib_NameOrder, 77).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, 77).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, 77).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 77).KeySpace, 11, (char*)"FstreamSet");
			GetEleOrder(ESM_Lib_NameOrder, 78).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 78).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 78).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 78).KeySpace, 28, (char*)"GetADomainEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, 79).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 79).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 79).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 79).KeySpace, 27, (char*)"GetARangeEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, 80).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 80).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 80).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 80).KeySpace, 16, (char*)"GetArraySection");
			GetEleOrder(ESM_Lib_NameOrder, 81).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 81).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 81).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 81).KeySpace, 19, (char*)"GetCharFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, 82).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, 82).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, 82).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 82).KeySpace, 33, (char*)"GetDeteminingStateEdgeExpression");
			GetEleOrder(ESM_Lib_NameOrder, 83).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 83).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 83).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 83).KeySpace, 26, (char*)"GetElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 84).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 84).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 84).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 84).KeySpace, 21, (char*)"GetElementFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, 85).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 85).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 85).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 85).KeySpace, 22, (char*)"GetElementFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, 86).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 86).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 86).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 86).KeySpace, 18, (char*)"GetElementPointer");
			GetEleOrder(ESM_Lib_NameOrder, 87).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 87).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 87).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 87).KeySpace, 19, (char*)"GetExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, 88).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 88).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 88).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 88).KeySpace, 19, (char*)"GetExpressionValue");
			GetEleOrder(ESM_Lib_NameOrder, 89).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 89).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 89).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 89).KeySpace, 16, (char*)"GetFstreamSeekG");
			GetEleOrder(ESM_Lib_NameOrder, 90).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 90).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 90).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 90).KeySpace, 16, (char*)"GetFstreamSeekP");
			GetEleOrder(ESM_Lib_NameOrder, 91).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 91).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 91).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 91).KeySpace, 17, (char*)"GetMapThreadTime");
			GetEleOrder(ESM_Lib_NameOrder, 92).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 92).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 92).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 92).KeySpace, 20, (char*)"GetPairFirstElement");
			GetEleOrder(ESM_Lib_NameOrder, 93).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 93).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 93).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 93).KeySpace, 22, (char*)"GetPairSecoundElement");
			GetEleOrder(ESM_Lib_NameOrder, 94).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 94).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 94).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 94).KeySpace, 12, (char*)"GetPointerS");
			GetEleOrder(ESM_Lib_NameOrder, 95).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, 95).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, 95).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 95).KeySpace, 30, (char*)"GetRandomZeroUIntInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 96).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 96).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 96).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 96).KeySpace, 16, (char*)"GetSetParameter");
			GetEleOrder(ESM_Lib_NameOrder, 97).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 97).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 97).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 97).KeySpace, 21, (char*)"GetStreamFromFstream");
			GetEleOrder(ESM_Lib_NameOrder, 98).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 98).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 98).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 98).KeySpace, 24, (char*)"GetStreamNameFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, 99).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 99).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 99).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 99).KeySpace, 17, (char*)"GetSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, 100).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 100).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 100).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 100).KeySpace, 18, (char*)"GetUIntFromESMLib");
			GetEleOrder(ESM_Lib_NameOrder, 101).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 101).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 101).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 101).KeySpace, 20, (char*)"HeadPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 102).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 102).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 102).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 102).KeySpace, 19, (char*)"InitializeCodeBase");
			GetEleOrder(ESM_Lib_NameOrder, 103).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, 103).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, 103).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 103).KeySpace, 7, (char*)"IntSet");
			GetEleOrder(ESM_Lib_NameOrder, 104).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 104).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 104).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 104).KeySpace, 13, (char*)"IntSuccessor");
			GetEleOrder(ESM_Lib_NameOrder, 105).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 105).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 105).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 105).KeySpace, 8, (char*)"IntZero");
			GetEleOrder(ESM_Lib_NameOrder, 106).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 106).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 106).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 106).KeySpace, 20, (char*)"JumpDeteminingState");
			GetEleOrder(ESM_Lib_NameOrder, 107).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 107).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 107).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 107).KeySpace, 12, (char*)"LexOrderEES");
			GetEleOrder(ESM_Lib_NameOrder, 108).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 108).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 108).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 108).KeySpace, 18, (char*)"LexOrderEESSelect");
			GetEleOrder(ESM_Lib_NameOrder, 109).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 109).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 109).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 109).KeySpace, 16, (char*)"DefragmentLexOrderEES");
			GetEleOrder(ESM_Lib_NameOrder, 110).Size = /*      */38;
			GetEleOrder(ESM_Lib_NameOrder, 110).KeySpace = new char[38];
			if (GetEleOrder(ESM_Lib_NameOrder, 110).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 110).KeySpace, 38, (char*)"LoginElementIndexInElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 111).Size = /*      */38;
			GetEleOrder(ESM_Lib_NameOrder, 111).KeySpace = new char[38];
			if (GetEleOrder(ESM_Lib_NameOrder, 111).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 111).KeySpace, 38, (char*)"LoginElementIndexInElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 112).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 112).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 112).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 112).KeySpace, 25, (char*)"LowercaseAlphabetANSISet");
			GetEleOrder(ESM_Lib_NameOrder, 113).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 113).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 113).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 113).KeySpace, 21, (char*)"MapActiveOrderActive");
			GetEleOrder(ESM_Lib_NameOrder, 114).Size = /*      */34;
			GetEleOrder(ESM_Lib_NameOrder, 114).KeySpace = new char[34];
			if (GetEleOrder(ESM_Lib_NameOrder, 114).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 114).KeySpace, 34, (char*)"MapActiveOrderActiveTestParameter");
			GetEleOrder(ESM_Lib_NameOrder, 115).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 115).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 115).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 115).KeySpace, 21, (char*)"MapActiveOrderIfJump");
			GetEleOrder(ESM_Lib_NameOrder, 116).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 116).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 116).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 116).KeySpace, 27, (char*)"MapActiveOrderIndexPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 117).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 117).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 117).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 117).KeySpace, 19, (char*)"MapActiveOrderJump");
			GetEleOrder(ESM_Lib_NameOrder, 118).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 118).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 118).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 118).KeySpace, 18, (char*)"MapActiveOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 119).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, 119).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, 119).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 119).KeySpace, 7, (char*)"MapSet");
			GetEleOrder(ESM_Lib_NameOrder, 120).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 120).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 120).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 120).KeySpace, 13, (char*)"NewActiveMap");
			GetEleOrder(ESM_Lib_NameOrder, 121).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 121).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 121).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 121).KeySpace, 26, (char*)"NewBaseFileAddressElement");
			GetEleOrder(ESM_Lib_NameOrder, 122).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 122).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 122).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 122).KeySpace, 14, (char*)"NewBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 123).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 123).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 123).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 123).KeySpace, 23, (char*)"NewDeteminingStateEdge");
			GetEleOrder(ESM_Lib_NameOrder, 124).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 124).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 124).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 124).KeySpace, 23, (char*)"NewDeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, 125).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 125).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 125).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 125).KeySpace, 16, (char*)"NewDoubleMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 126).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 126).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 126).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 126).KeySpace, 19, (char*)"NewESMLibNameOrder");
			GetEleOrder(ESM_Lib_NameOrder, 127).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 127).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 127).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 127).KeySpace, 15, (char*)"NewESMLibOrder");
			GetEleOrder(ESM_Lib_NameOrder, 128).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 128).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 128).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 128).KeySpace, 26, (char*)"NewElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 129).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, 129).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, 129).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 129).KeySpace, 30, (char*)"NewElementEnvironmentSearcher");
			GetEleOrder(ESM_Lib_NameOrder, 130).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 130).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 130).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 130).KeySpace, 14, (char*)"NewExpression");
			GetEleOrder(ESM_Lib_NameOrder, 131).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 131).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 131).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 131).KeySpace, 28, (char*)"NewExpressionSuperIndexNode");
			GetEleOrder(ESM_Lib_NameOrder, 132).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, 132).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, 132).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 132).KeySpace, 11, (char*)"NewFstream");
			GetEleOrder(ESM_Lib_NameOrder, 133).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 133).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 133).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 133).KeySpace, 15, (char*)"NewLexOrderEES");
			GetEleOrder(ESM_Lib_NameOrder, 134).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 134).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 134).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 134).KeySpace, 15, (char*)"NewOrderedPair");
			GetEleOrder(ESM_Lib_NameOrder, 135).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 135).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 135).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 135).KeySpace, 27, (char*)"NewStandedTernaryFormInter");
			GetEleOrder(ESM_Lib_NameOrder, 136).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, 136).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, 136).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 136).KeySpace, 33, (char*)"NewSubElementEnvironmentSearcher");
			GetEleOrder(ESM_Lib_NameOrder, 137).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 137).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 137).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 137).KeySpace, 15, (char*)"NewUIntElement");
			GetEleOrder(ESM_Lib_NameOrder, 138).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 138).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 138).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 138).KeySpace, 20, (char*)"NewUIntElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 139).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 139).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 139).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 139).KeySpace, 13, (char*)"NextCodeBase");
			GetEleOrder(ESM_Lib_NameOrder, 140).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 140).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 140).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 140).KeySpace, 15, (char*)"NullElementSet");
			GetEleOrder(ESM_Lib_NameOrder, 141).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 141).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 141).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 141).KeySpace, 8, (char*)"NullSet");
			GetEleOrder(ESM_Lib_NameOrder, 142).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 142).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 142).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 142).KeySpace, 12, (char*)"OpenFstream");
			GetEleOrder(ESM_Lib_NameOrder, 143).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 143).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 143).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 143).KeySpace, 18, (char*)"OpenFstreamByPara");
			GetEleOrder(ESM_Lib_NameOrder, 144).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 144).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 144).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 144).KeySpace, 25, (char*)"OpenFstreamParameterPair");
			GetEleOrder(ESM_Lib_NameOrder, 145).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 145).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 145).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 145).KeySpace, 15, (char*)"OrderedPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 146).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 146).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 146).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 146).KeySpace, 23, (char*)"PairInSetPairParameter");
			GetEleOrder(ESM_Lib_NameOrder, 147).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 147).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 147).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 147).KeySpace, 18, (char*)"PairInSetPairTest");
			GetEleOrder(ESM_Lib_NameOrder, 148).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, 148).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, 148).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 148).KeySpace, 30, (char*)"PermutationDeviceParameterSet");
			GetEleOrder(ESM_Lib_NameOrder, 149).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 149).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 149).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 149).KeySpace, 12, (char*)"PointerSSet");
			GetEleOrder(ESM_Lib_NameOrder, 150).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 150).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 150).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 150).KeySpace, 20, (char*)"PointerSUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 151).Size = /*      */11;
			GetEleOrder(ESM_Lib_NameOrder, 151).KeySpace = new char[11];
			if (GetEleOrder(ESM_Lib_NameOrder, 151).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 151).KeySpace, 11, (char*)"PointerSet");
			GetEleOrder(ESM_Lib_NameOrder, 152).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 152).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 152).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 152).KeySpace, 17, (char*)"PushElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 153).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 153).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 153).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 153).KeySpace, 28, (char*)"PutADomainEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, 154).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 154).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 154).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 154).KeySpace, 27, (char*)"PutARangeEleMapActiveOrder");
			GetEleOrder(ESM_Lib_NameOrder, 155).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 155).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 155).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 155).KeySpace, 16, (char*)"PutArraySection");
			GetEleOrder(ESM_Lib_NameOrder, 156).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 156).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 156).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 156).KeySpace, 17, (char*)"PutCharToFstream");
			GetEleOrder(ESM_Lib_NameOrder, 157).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 157).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 157).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 157).KeySpace, 26, (char*)"PutElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 158).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 158).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 158).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 158).KeySpace, 20, (char*)"PutElementToFstream");
			GetEleOrder(ESM_Lib_NameOrder, 159).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 159).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 159).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 159).KeySpace, 19, (char*)"PutExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, 160).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 160).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 160).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 160).KeySpace, 20, (char*)"PutPairFirstElement");
			GetEleOrder(ESM_Lib_NameOrder, 161).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 161).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 161).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 161).KeySpace, 22, (char*)"PutPairSecoundElement");
			GetEleOrder(ESM_Lib_NameOrder, 162).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 162).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 162).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 162).KeySpace, 12, (char*)"PutPointerS");
			GetEleOrder(ESM_Lib_NameOrder, 163).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 163).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 163).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 163).KeySpace, 19, (char*)"PutStreamToFstream");
			GetEleOrder(ESM_Lib_NameOrder, 164).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 164).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 164).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 164).KeySpace, 17, (char*)"PutSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, 165).Size = /*      */47;
			GetEleOrder(ESM_Lib_NameOrder, 165).KeySpace = new char[47];
			if (GetEleOrder(ESM_Lib_NameOrder, 165).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 165).KeySpace, 47, (char*)"RandomByProbabilityDistributionDescriptionPair");
			GetEleOrder(ESM_Lib_NameOrder, 166).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 166).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 166).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 166).KeySpace, 22, (char*)"RandomPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 167).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 167).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 167).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 167).KeySpace, 25, (char*)"RandomUniformRealInRange");
			GetEleOrder(ESM_Lib_NameOrder, 168).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 168).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 168).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 168).KeySpace, 24, (char*)"ReleaseCodeBaseMapOrder");
			GetEleOrder(ESM_Lib_NameOrder, 169).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 169).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 169).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 169).KeySpace, 27, (char*)"ReleaseDeteminingStateHead");
			GetEleOrder(ESM_Lib_NameOrder, 170).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 170).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 170).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 170).KeySpace, 19, (char*)"ReleaseESMLibOrder");
			GetEleOrder(ESM_Lib_NameOrder, 171).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 171).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 171).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 171).KeySpace, 15, (char*)"ReleaseElement");
			GetEleOrder(ESM_Lib_NameOrder, 172).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 172).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 172).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 172).KeySpace, 18, (char*)"ReleaseExpression");
			GetEleOrder(ESM_Lib_NameOrder, 173).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 173).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 173).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 173).KeySpace, 24, (char*)"ReleaseExpressionDomain");
			GetEleOrder(ESM_Lib_NameOrder, 174).Size = /*      */23;
			GetEleOrder(ESM_Lib_NameOrder, 174).KeySpace = new char[23];
			if (GetEleOrder(ESM_Lib_NameOrder, 174).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 174).KeySpace, 23, (char*)"ReleaseExpressionRange");
			GetEleOrder(ESM_Lib_NameOrder, 175).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 175).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 175).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 175).KeySpace, 20, (char*)"ReleaseLibNameOrder");
			GetEleOrder(ESM_Lib_NameOrder, 176).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 176).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 176).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 176).KeySpace, 14, (char*)"ResizeElement");
			GetEleOrder(ESM_Lib_NameOrder, 177).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 177).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 177).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 177).KeySpace, 16, (char*)"ResumeMapThread");
			GetEleOrder(ESM_Lib_NameOrder, 178).Size = /*      */21;
			GetEleOrder(ESM_Lib_NameOrder, 178).KeySpace = new char[21];
			if (GetEleOrder(ESM_Lib_NameOrder, 178).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 178).KeySpace, 21, (char*)"SameInitialSubStream");
			GetEleOrder(ESM_Lib_NameOrder, 179).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 179).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 179).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 179).KeySpace, 25, (char*)"SelectElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 180).Size = /*      */39;
			GetEleOrder(ESM_Lib_NameOrder, 180).KeySpace = new char[39];
			if (GetEleOrder(ESM_Lib_NameOrder, 180).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 180).KeySpace, 39, (char*)"SelectElementIndexInElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 181).Size = /*      */42;
			GetEleOrder(ESM_Lib_NameOrder, 181).KeySpace = new char[42];
			if (GetEleOrder(ESM_Lib_NameOrder, 181).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 181).KeySpace, 42, (char*)"SelectElementIndexInSubElementEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 182).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 182).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 182).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 182).KeySpace, 28, (char*)"SelectQuoteEESOrderInEENode");
			GetEleOrder(ESM_Lib_NameOrder, 183).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 183).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 183).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 183).KeySpace, 28, (char*)"SelectSubEESFromEnvironment");
			GetEleOrder(ESM_Lib_NameOrder, 184).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 184).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 184).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 184).KeySpace, 17, (char*)"SetBelongElement");
			GetEleOrder(ESM_Lib_NameOrder, 185).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, 185).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, 185).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 185).KeySpace, 33, (char*)"SetDeteminingStateEdgeExpression");
			GetEleOrder(ESM_Lib_NameOrder, 186).Size = /*      */35;
			GetEleOrder(ESM_Lib_NameOrder, 186).KeySpace = new char[35];
			if (GetEleOrder(ESM_Lib_NameOrder, 186).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 186).KeySpace, 35, (char*)"SetDeteminingStateEdgeOperationMap");
			GetEleOrder(ESM_Lib_NameOrder, 187).Size = /*      */38;
			GetEleOrder(ESM_Lib_NameOrder, 187).KeySpace = new char[38];
			if (GetEleOrder(ESM_Lib_NameOrder, 187).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 187).KeySpace, 38, (char*)"SetDeteminingStateEdgeTransmitElement");
			GetEleOrder(ESM_Lib_NameOrder, 188).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, 188).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, 188).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 188).KeySpace, 32, (char*)"SetDeteminingStateHeadFirstNode");
			GetEleOrder(ESM_Lib_NameOrder, 189).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, 189).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, 189).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 189).KeySpace, 32, (char*)"SetDeteminingStateHeadNodeOrder");
			GetEleOrder(ESM_Lib_NameOrder, 190).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, 190).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, 190).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 190).KeySpace, 29, (char*)"SetDeteminingStateHeadStream");
			GetEleOrder(ESM_Lib_NameOrder, 191).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 191).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 191).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 191).KeySpace, 28, (char*)"SetDeteminingStateNextState");
			GetEleOrder(ESM_Lib_NameOrder, 192).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, 192).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, 192).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 192).KeySpace, 29, (char*)"SetDeteminingStateNoteByEdge");
			GetEleOrder(ESM_Lib_NameOrder, 193).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 193).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 193).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 193).KeySpace, 17, (char*)"SetExpressionMap");
			GetEleOrder(ESM_Lib_NameOrder, 194).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 194).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 194).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 194).KeySpace, 16, (char*)"SetFstreamSeekG");
			GetEleOrder(ESM_Lib_NameOrder, 195).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 195).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 195).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 195).KeySpace, 16, (char*)"SetFstreamSeekP");
			GetEleOrder(ESM_Lib_NameOrder, 196).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 196).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 196).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 196).KeySpace, 16, (char*)"SetInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 197).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 197).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 197).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 197).KeySpace, 25, (char*)"SetInBoolMatrixParameter");
			GetEleOrder(ESM_Lib_NameOrder, 198).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 198).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 198).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 198).KeySpace, 19, (char*)"SetOneInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 199).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 199).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 199).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 199).KeySpace, 8, (char*)"SetPair");
			GetEleOrder(ESM_Lib_NameOrder, 200).Size = /*      */7;
			GetEleOrder(ESM_Lib_NameOrder, 200).KeySpace = new char[7];
			if (GetEleOrder(ESM_Lib_NameOrder, 200).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 200).KeySpace, 7, (char*)"SetSet");
			GetEleOrder(ESM_Lib_NameOrder, 201).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 201).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 201).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 201).KeySpace, 16, (char*)"SetSetParameter");
			GetEleOrder(ESM_Lib_NameOrder, 202).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 202).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 202).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 202).KeySpace, 28, (char*)"SetStandedTernaryFormEENode");
			GetEleOrder(ESM_Lib_NameOrder, 203).Size = /*      */30;
			GetEleOrder(ESM_Lib_NameOrder, 203).KeySpace = new char[30];
			if (GetEleOrder(ESM_Lib_NameOrder, 203).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 203).KeySpace, 30, (char*)"SetStandedTernaryFormEESOrder");
			GetEleOrder(ESM_Lib_NameOrder, 204).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 204).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 204).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 204).KeySpace, 28, (char*)"SetStandedTernaryFormSubEES");
			GetEleOrder(ESM_Lib_NameOrder, 205).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 205).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 205).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 205).KeySpace, 20, (char*)"SetZeroInBoolMatrix");
			GetEleOrder(ESM_Lib_NameOrder, 206).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 206).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 206).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 206).KeySpace, 24, (char*)"ShallowGetSubExpression");
			GetEleOrder(ESM_Lib_NameOrder, 207).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 207).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 207).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 207).KeySpace, 27, (char*)"SortElementEnvironmentNode");
			GetEleOrder(ESM_Lib_NameOrder, 208).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 208).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 208).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 208).KeySpace, 19, (char*)"StandedTernaryForm");
			GetEleOrder(ESM_Lib_NameOrder, 209).Size = /*      */26;
			GetEleOrder(ESM_Lib_NameOrder, 209).KeySpace = new char[26];
			if (GetEleOrder(ESM_Lib_NameOrder, 209).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 209).KeySpace, 26, (char*)"StandedTernaryFormExecute");
			GetEleOrder(ESM_Lib_NameOrder, 210).Size = /*      */24;
			GetEleOrder(ESM_Lib_NameOrder, 210).KeySpace = new char[24];
			if (GetEleOrder(ESM_Lib_NameOrder, 210).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 210).KeySpace, 24, (char*)"StandedTernaryFormInter");
			GetEleOrder(ESM_Lib_NameOrder, 211).Size = /*      */32;
			GetEleOrder(ESM_Lib_NameOrder, 211).KeySpace = new char[32];
			if (GetEleOrder(ESM_Lib_NameOrder, 211).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 211).KeySpace, 32, (char*)"StreamLexicograhicalOrderBefore");
			GetEleOrder(ESM_Lib_NameOrder, 212).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 212).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 212).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 212).KeySpace, 15, (char*)"StreamToString");
			GetEleOrder(ESM_Lib_NameOrder, 213).Size = /*      */28;
			GetEleOrder(ESM_Lib_NameOrder, 213).KeySpace = new char[28];
			if (GetEleOrder(ESM_Lib_NameOrder, 213).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 213).KeySpace, 28, (char*)"StringPairOrderSelectSubEES");
			GetEleOrder(ESM_Lib_NameOrder, 214).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 214).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 214).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 214).KeySpace, 19, (char*)"StringPairOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 215).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 215).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 215).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 215).KeySpace, 10, (char*)"StringSet");
			GetEleOrder(ESM_Lib_NameOrder, 216).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 216).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 216).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 216).KeySpace, 15, (char*)"StringToStream");
			GetEleOrder(ESM_Lib_NameOrder, 217).Size = /*      */33;
			GetEleOrder(ESM_Lib_NameOrder, 217).KeySpace = new char[33];
			if (GetEleOrder(ESM_Lib_NameOrder, 217).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 217).KeySpace, 33, (char*)"SubElementEnvironmentSearcherSet");
			GetEleOrder(ESM_Lib_NameOrder, 218).Size = /*      */37;
			GetEleOrder(ESM_Lib_NameOrder, 218).KeySpace = new char[37];
			if (GetEleOrder(ESM_Lib_NameOrder, 218).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 218).KeySpace, 37, (char*)"SubElementEnvironmentSearcherToWhole");
			GetEleOrder(ESM_Lib_NameOrder, 219).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 219).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 219).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 219).KeySpace, 13, (char*)"SuperIndexGE");
			GetEleOrder(ESM_Lib_NameOrder, 220).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 220).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 220).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 220).KeySpace, 18, (char*)"SuperIndexGreater");
			GetEleOrder(ESM_Lib_NameOrder, 221).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 221).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 221).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 221).KeySpace, 13, (char*)"SuperIndexLE");
			GetEleOrder(ESM_Lib_NameOrder, 222).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 222).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 222).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 222).KeySpace, 15, (char*)"SuperIndexLess");
			GetEleOrder(ESM_Lib_NameOrder, 223).Size = /*      */22;
			GetEleOrder(ESM_Lib_NameOrder, 223).KeySpace = new char[22];
			if (GetEleOrder(ESM_Lib_NameOrder, 223).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 223).KeySpace, 22, (char*)"SuperIndexToElementRQ");
			GetEleOrder(ESM_Lib_NameOrder, 224).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 224).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 224).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 224).KeySpace, 17, (char*)"SuperIndexToUInt");
			GetEleOrder(ESM_Lib_NameOrder, 225).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 225).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 225).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 225).KeySpace, 17, (char*)"SuspendMapThread");
			GetEleOrder(ESM_Lib_NameOrder, 226).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 226).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 226).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 226).KeySpace, 12, (char*)"SwapElement");
			GetEleOrder(ESM_Lib_NameOrder, 227).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 227).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 227).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 227).KeySpace, 20, (char*)"TailPopElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 228).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 228).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 228).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 228).KeySpace, 20, (char*)"TranslateBoolToUInt");
			GetEleOrder(ESM_Lib_NameOrder, 229).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 229).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 229).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 229).KeySpace, 12, (char*)"TwoBoolPair");
			GetEleOrder(ESM_Lib_NameOrder, 230).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 230).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 230).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 230).KeySpace, 13, (char*)"TwoCharEqual");
			GetEleOrder(ESM_Lib_NameOrder, 231).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 231).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 231).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 231).KeySpace, 15, (char*)"TwoCharPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 232).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 232).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 232).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 232).KeySpace, 10, (char*)"TwoIntAdd");
			GetEleOrder(ESM_Lib_NameOrder, 233).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 233).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 233).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 233).KeySpace, 10, (char*)"TwoIntDiv");
			GetEleOrder(ESM_Lib_NameOrder, 234).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 234).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 234).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 234).KeySpace, 10, (char*)"TwoIntMul");
			GetEleOrder(ESM_Lib_NameOrder, 235).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 235).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 235).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 235).KeySpace, 14, (char*)"TwoIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 236).Size = /*      */10;
			GetEleOrder(ESM_Lib_NameOrder, 236).KeySpace = new char[10];
			if (GetEleOrder(ESM_Lib_NameOrder, 236).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 236).KeySpace, 10, (char*)"TwoIntSub");
			GetEleOrder(ESM_Lib_NameOrder, 237).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 237).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 237).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 237).KeySpace, 15, (char*)"TwoUIntPairSet");
			GetEleOrder(ESM_Lib_NameOrder, 238).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 238).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 238).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 238).KeySpace, 16, (char*)"TwoUIntSymmetry");
			GetEleOrder(ESM_Lib_NameOrder, 239).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 239).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 239).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 239).KeySpace, 20, (char*)"UIntGetElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 240).Size = /*      */25;
			GetEleOrder(ESM_Lib_NameOrder, 240).KeySpace = new char[25];
			if (GetEleOrder(ESM_Lib_NameOrder, 240).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 240).KeySpace, 25, (char*)"UIntGetQuoteElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 241).Size = /*      */18;
			GetEleOrder(ESM_Lib_NameOrder, 241).KeySpace = new char[18];
			if (GetEleOrder(ESM_Lib_NameOrder, 241).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 241).KeySpace, 18, (char*)"UIntOrderOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 242).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 242).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 242).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 242).KeySpace, 20, (char*)"UIntPutElementOrder");
			GetEleOrder(ESM_Lib_NameOrder, 243).Size = /*      */8;
			GetEleOrder(ESM_Lib_NameOrder, 243).KeySpace = new char[8];
			if (GetEleOrder(ESM_Lib_NameOrder, 243).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 243).KeySpace, 8, (char*)"UIntSet");
			GetEleOrder(ESM_Lib_NameOrder, 244).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 244).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 244).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 244).KeySpace, 17, (char*)"UIntToSuperIndex");
			GetEleOrder(ESM_Lib_NameOrder, 245).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 245).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 245).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 245).KeySpace, 19, (char*)"UniversalIndexPair");
			GetEleOrder(ESM_Lib_NameOrder, 246).Size = /*      */13;
			GetEleOrder(ESM_Lib_NameOrder, 246).KeySpace = new char[13];
			if (GetEleOrder(ESM_Lib_NameOrder, 246).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 246).KeySpace, 13, (char*)"UniversalSet");
			GetEleOrder(ESM_Lib_NameOrder, 247).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 247).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 247).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 247).KeySpace, 14, (char*)"UnsignedIntGE");
			GetEleOrder(ESM_Lib_NameOrder, 248).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 248).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 248).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 248).KeySpace, 19, (char*)"UnsignedIntGreater");
			GetEleOrder(ESM_Lib_NameOrder, 249).Size = /*      */14;
			GetEleOrder(ESM_Lib_NameOrder, 249).KeySpace = new char[14];
			if (GetEleOrder(ESM_Lib_NameOrder, 249).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 249).KeySpace, 14, (char*)"UnsignedIntLE");
			GetEleOrder(ESM_Lib_NameOrder, 250).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 250).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 250).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 250).KeySpace, 16, (char*)"UnsignedIntLess");
			GetEleOrder(ESM_Lib_NameOrder, 251).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 251).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 251).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 251).KeySpace, 20, (char*)"UnsignedIntOrderSet");
			GetEleOrder(ESM_Lib_NameOrder, 252).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 252).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 252).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 252).KeySpace, 20, (char*)"WinFileGetAllString");
			GetEleOrder(ESM_Lib_NameOrder, 253).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 253).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 253).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 253).KeySpace, 27, (char*)"WinFileGetExpressionStream");
			GetEleOrder(ESM_Lib_NameOrder, 254).Size = /*      */31;
			GetEleOrder(ESM_Lib_NameOrder, 254).KeySpace = new char[31];
			if (GetEleOrder(ESM_Lib_NameOrder, 254).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 254).KeySpace, 31, (char*)"WinFileGetExpressionSuperIndex");
			GetEleOrder(ESM_Lib_NameOrder, 255).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 255).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 255).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 255).KeySpace, 19, (char*)"WinFileGetSTFOrder");
			GetEleOrder(ESM_Lib_NameOrder, 256).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, 256).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, 256).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 256).KeySpace, 29, (char*)"WinFileGetStandedTernaryForm");
			GetEleOrder(ESM_Lib_NameOrder, 257).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 257).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 257).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 257).KeySpace, 17, (char*)"WinFileGetString");
			GetEleOrder(ESM_Lib_NameOrder, 258).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 258).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 258).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 258).KeySpace, 15, (char*)"WinFileGetUInt");
			GetEleOrder(ESM_Lib_NameOrder, 259).Size = /*      */20;
			GetEleOrder(ESM_Lib_NameOrder, 259).KeySpace = new char[20];
			if (GetEleOrder(ESM_Lib_NameOrder, 259).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 259).KeySpace, 20, (char*)"WinFilePutAllString");
			GetEleOrder(ESM_Lib_NameOrder, 260).Size = /*      */27;
			GetEleOrder(ESM_Lib_NameOrder, 260).KeySpace = new char[27];
			if (GetEleOrder(ESM_Lib_NameOrder, 260).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 260).KeySpace, 27, (char*)"WinFilePutExpressionStream");
			GetEleOrder(ESM_Lib_NameOrder, 261).Size = /*      */31;
			GetEleOrder(ESM_Lib_NameOrder, 261).KeySpace = new char[31];
			if (GetEleOrder(ESM_Lib_NameOrder, 261).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 261).KeySpace, 31, (char*)"WinFilePutExpressionSuperIndex");
			GetEleOrder(ESM_Lib_NameOrder, 262).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 262).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 262).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 262).KeySpace, 15, (char*)"WinFilePutLine");
			GetEleOrder(ESM_Lib_NameOrder, 263).Size = /*      */19;
			GetEleOrder(ESM_Lib_NameOrder, 263).KeySpace = new char[19];
			if (GetEleOrder(ESM_Lib_NameOrder, 263).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 263).KeySpace, 19, (char*)"WinFilePutSTFOrder");
			GetEleOrder(ESM_Lib_NameOrder, 264).Size = /*      */16;
			GetEleOrder(ESM_Lib_NameOrder, 264).KeySpace = new char[16];
			if (GetEleOrder(ESM_Lib_NameOrder, 264).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 264).KeySpace, 16, (char*)"WinFilePutSpace");
			GetEleOrder(ESM_Lib_NameOrder, 265).Size = /*      */29;
			GetEleOrder(ESM_Lib_NameOrder, 265).KeySpace = new char[29];
			if (GetEleOrder(ESM_Lib_NameOrder, 265).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 265).KeySpace, 29, (char*)"WinFilePutStandedTernaryForm");
			GetEleOrder(ESM_Lib_NameOrder, 266).Size = /*      */17;
			GetEleOrder(ESM_Lib_NameOrder, 266).KeySpace = new char[17];
			if (GetEleOrder(ESM_Lib_NameOrder, 266).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 266).KeySpace, 17, (char*)"WinFilePutString");
			GetEleOrder(ESM_Lib_NameOrder, 267).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 267).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 267).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 267).KeySpace, 15, (char*)"WinFilePutUInt");
			GetEleOrder(ESM_Lib_NameOrder, 268).Size = /*      */15;
			GetEleOrder(ESM_Lib_NameOrder, 268).KeySpace = new char[15];
			if (GetEleOrder(ESM_Lib_NameOrder, 268).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 268).KeySpace, 15, (char*)"WindowsAddress");
			GetEleOrder(ESM_Lib_NameOrder, 269).Size = /*      */12;
			GetEleOrder(ESM_Lib_NameOrder, 269).KeySpace = new char[12];
			if (GetEleOrder(ESM_Lib_NameOrder, 269).KeySpace == nullptr) {
				return false;
			}
			strcpy_s(GetEleOrder(ESM_Lib_NameOrder, 269).KeySpace, 12, (char*)"ZeroElement");
		}

		return true;
	}

	Map NewESMLibNameOrder(&NullElementSet, &NullElementSet, NewESMLibNameOrderFunction);

	bool ReleaseLibNameOrderFunction(Element& Domain, Element& Range)
	{
		for (unsigned int midI = 0; midI < LibElementNumber; midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(ESM_Lib_NameOrder, midI));
		}
		return ReleaseElementFunction(EmptyElement, ESM_Lib_NameOrder);
	}

	Map ReleaseLibNameOrder(&NullElementSet, &NullElementSet, ReleaseLibNameOrderFunction);

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range)
	{
#ifdef _DEBUG
		unsigned int UInt = GetUIntElement(Domain);
#endif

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

		unsigned int Index;
		unsigned int Start = 0;
		unsigned int End = LibElementNumber;

		while (1) {
			if (Start >= End) {
				GetUIntElement(Range) = UINT_MAX;
				return false;
			}
			Index = Start + (End - Start) / 2;
			GetEleOrder(StringPair, 1) |= GetEleOrder(ESM_Lib_NameOrder, Index);

#ifdef _DEBUG
			Element* EleTest1 = &GetEleOrder(StringPair, 0);
			Element* EleTest2 = &GetEleOrder(StringPair, 1);
#endif

			StreamLexicographicalOrderBeforeFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				End = Index;
				continue;
			}
			ElementEqualFunction(StringPair, BoolState);
			if (GetBoolElement(BoolState)) {
				GetUIntElement(Range) = Index;
				return true;
			}
			else {
				Start = Index + 1;
			}
		}
	}

	Map GetUIntFromESMLib(&StreamSet, &UIntSet, GetUIntFromESMLibFunction);

	bool GetStreamNameFromESMLibFunction(Element& Domain, Element& Range)
	{
		return CopyElementFunction(GetEleOrder(ESM_Lib_NameOrder, GetUIntElement(Domain)), Range);
	}

	Map GetStreamNameFromESMLib(&UIntSet, &NullElementSet, &GetStreamNameFromESMLibFunction);
}