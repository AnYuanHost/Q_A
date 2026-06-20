#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	bool WinFileGetStandedTernaryFormFunction(Element& Domain, Element& Range);

	extern Map WinFileGetStandedTernaryForm;

	bool WinFilePutStandedTernaryFormFunction(Element& Domain, Element& Range);

	extern Map WinFilePutStandedTernaryForm;

	bool WinFileGetSTFOrderFunction(Element& Domain, Element& Range);

	extern Map WinFileGetSTFOrder;

	bool WinFilePutSTFOrderFunction(Element& Domain, Element& Range);

	extern Map WinFilePutSTFOrder;
}