#include"All_Bootstrap_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"

#include<iostream>

int main()
{
	std::cout << "Bootstrap_Base SolutionMatch unit test\n";

	bool Result = Q_A::Code_Test::SolutionMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);

	bool SingleResult = Q_A::Code_Test::SingleMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);

	std::cout << "SingleMatch: " << (SingleResult ? "PASS" : "FAIL") << "\n";
	std::cout << (Result && SingleResult ? "Result: PASS\n" : "Result: FAIL\n");
	return (Result && SingleResult) ? 0 : 1;
}
