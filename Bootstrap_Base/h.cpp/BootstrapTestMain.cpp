#include"All_Bootstrap_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"

#include<iostream>

int main()
{
	std::cout << "Bootstrap_Base unit tests\n";

	// Run the self-contained classification test first and flush, so its result
	// is visible even if a later (pre-existing) test crashes.
	bool ClassifyResult = Q_A::Code_Test::SolutionParentClassifyBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SolutionParentClassify: " << (ClassifyResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool SingleResult = Q_A::Code_Test::SingleMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SingleMatch: " << (SingleResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool Result = Q_A::Code_Test::SolutionMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SolutionMatch: " << (Result ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	// KRS load test is self-contained (file-level reads only).
	bool KRSResult = Q_A::Code_Test::BootstrapKRSLoadTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "BootstrapKRSLoad: " << (KRSResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	std::cout << (Result && SingleResult && ClassifyResult && KRSResult ? "Result: PASS\n" : "Result: FAIL\n");
	return (Result && SingleResult && ClassifyResult && KRSResult) ? 0 : 1;
}
