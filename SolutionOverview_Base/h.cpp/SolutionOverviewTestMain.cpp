#include"SolutionOverview_Base.h"
#include<iostream>

int main()
{
	Q_A::SolutionOverviewRecordView R;
	Q_A::SolutionOverviewQueryImpl("SolutionBootstrap", R);
	std::cout << "[SolutionOverview_Base] standalone self-test query SolutionBootstrap foundInCatalog="
		<< (R.FoundInCatalog ? 1 : 0) << " foundInIntentionality="
		<< (R.FoundInIntentionality ? 1 : 0) << "\n";
	return 0;
}
