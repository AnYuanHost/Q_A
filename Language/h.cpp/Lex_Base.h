#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"../../I_O/h.cpp/All_I_O.h"
#include"../../Math/h.cpp/All_Math.h"
#include"Stream_Base.h"

namespace Q_A {

	bool DeteminingStateEdgeSetTest(Element& Ele, Set& S);

	extern Set DeteminingStateEdgeSet;

	bool DeteminingStateNoteTest(Element& Ele, Set& S);

	extern Set DeteminingStateNote;

	bool DeteminingStateHeadTest(Element& Ele, Set& S);

	extern Set DeteminingStateHead;


}