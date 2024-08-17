#pragma once
#include"ElementEnvironment.h"
#include"../../Language/h.cpp/Stream_Base.h"

namespace Q_A {
	bool LexOrderEESSelectFunction(Element& Domain, Element& Range);

	extern Map LexOrderEESSelect;

	bool LexOrderEESSortFunction(Element& Domain, Element& Range);

	extern Map LexOrderEESSort;

	bool NewLexOrderEESDefaultParameterFunction(Element& Domain, Element& Range);

	extern Map NewLexOrderEESDefaultParameter;

	extern Element LexOrderEESDefaultParameter;

	bool NewLexOrderEESFunction(Element& Domain, Element& Range);

	extern Map NewLexOrderEES;

	
}