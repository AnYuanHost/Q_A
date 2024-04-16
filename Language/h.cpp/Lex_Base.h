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

	bool NewDeteminingStateEdgeFunction(Element& Domain, Element& Range);

	extern Map NewDeteminingStateEdge;

	bool SetDeteminingStateEdgeExpressionFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingStateEdgeExpression;

	bool SetDeteminingStateNextStateFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingStateNextState;

	bool SetDeteminingStateEdgeOperationMapFunction(Element& Domain, Element& Range);

	extern Map SetDeteiningStateEdgeOperationMap;

	bool SetDeteminingStateEdgeTransmitMapFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingStateEdgeTransmitMap;

	bool GetDeteminingStateEdgeExpressionFunction(Element& Domain, Element& Range);

	extern Map GetDeteminingStateEdgeExpression;

#define NewDeteminingStateNodeFunction NewUIntElementOrderFunction

#define NewDeteminingStateNode NewUIntElementOrder

	bool SetDeteminingStateNoteByEdgeFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingStateNoteByEdge;

	bool NewDeteminingHeadFunction(Element& Domain, Element& Range);

	extern Map NewDeteminingHead;

	bool SetDeteminingHeadStreamFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingHeadStream;

	bool SetDeteminingHeadNodeOrderFunction(Element& Domain, Element& Range);

	extern Map SetDeteminingHeadNodeOrder;

}