#pragma once
#include "stdio.h"
#include "E_S_M/h.cpp/All_E_S_M.h"
#include "Language\h.cpp\Stream_Base.h"
#include "E_S_M\h.cpp\Exception.h"
#include <stdlib.h>

namespace Q_A {

		bool CMDGetStringLineFunction(Element& Domain, Element& Range);

		extern Map CMDGetStringLine;

		bool CMDPutStringLineFunction(Element& Domain, Element& Range);

		extern Map CMDPutStringLine;

		bool CMDcommandFunction(Element& Domain, Element& Range);

		extern Map CMDcommand;
	}
