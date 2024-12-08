#pragma once
#include"../../ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"../../Language_IO/h.cpp/Stream_WinFile.h"

namespace Q_A {
	struct StandedTernaryFormInterpreter {
		Element* EleOrder;
		unsigned int OrderLength;
		unsigned int InterpreterIndex;

		Element SubEESIndex;

		Element midMap;
		Element EleParameter;
		Element midUInt1, midUInt2;
		Element SuperIndex;
		Element midEle;
		Element* EENode;
		Element LoginPair;
		bool State1, State2;

		StandedTernaryFormInterpreter();
		
		bool SetElementEnvironmentNode(Element& EE);

		bool SetSubEES(Element& SubEESName);

		bool SetEleOrder(Element& ElementOrder);

		bool InterpretStep();
	};

	bool StandedTernaryFormTest(Element& Ele, Set& S);

	extern Set StandedTernaryForm;

#define GetSTFInterElement(Ele) (*((StandedTernaryFormInterpreter*)Ele.KeySpace))

	bool StandedTernaryFormInterTest(Element& Ele, Set& S);

	extern Set StandedTernaryFormInter;

	bool NewStandedTernaryFormInterFunction(Element& Domain, Element& Range);

	extern Map NewStandedTernaryFormInter;

	bool SetStandedTernaryFormEENodeFunction(Element& Domain, Element& Range);

	extern Map SetStandedTernaryFormEENode;

	bool SetStandedTernaryFormSubEESFunction(Element& Domain, Element& Range);

	extern Map SetStandedTernaryFormSubEES;

	bool SetStandedTernaryFormEESOrderFunction(Element& Domain, Element& Range);

	extern Map SetStandedTernaryFormEESOrder;

	bool StandedTernaryFormExecuteFunction(Element& Domain, Element& Range);

	extern Map StandedTernaryFormExecute;
}