#include"MapOverview_Base.h"
#include<iostream>

int main()
{
	Q_A::MapOverviewRecordView R;
	Q_A::MapOverviewQueryImpl("UIntAdd", R);
	std::cout << "[MapOverview_Base] standalone self-test query UIntAdd foundInSearchers="
		<< (R.FoundInSearchers ? 1 : 0) << " foundInIntentionality="
		<< (R.FoundInIntentionality ? 1 : 0) << "\n";
	return 0;
}
