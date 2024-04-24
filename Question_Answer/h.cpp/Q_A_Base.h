#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"../../ESM_Manage/h.cpp/All_ESM_Manage.h"

namespace Q_A {

#define RQSetTest MapSetTest

#define RQSet MapSet

	bool SuperIndexToElementRQFunction(Element& Domain, Element& Range);

	extern Map SuperIndexToElementRQ;

	bool ElementNameToSuperIndexRQFunction(Element& Domain, Element& Range);

	extern Map ElementNameToSuperIndexRQ;


}