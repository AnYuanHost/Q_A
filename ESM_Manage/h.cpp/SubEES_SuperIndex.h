#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include<mutex>

namespace Q_A {
	// KRS 写互斥：超索引语境（SuperIndexSubEES）字典增删改的全局串行点——
	// 写原语（Login/Logout/Put*/Retain/Defragment）与宿主读 op（如
	// kbase.objects 页表枚举）共用，防止写线程与枚举线程并发遍历页表。
	extern std::recursive_mutex KRSWriteMutex;

	// 合并库存档写互斥：merged.txt 快照+落盘的串行排序点——快照在
	// KRSWriteMutex 内完成、文件重写在 KRSWriteMutex 外本互斥内执行，
	// 保证落盘顺序=快照顺序且慢速 I/O 不阻塞后续内存变更。
	extern std::mutex KRSMergedFileMutex;

	namespace SuperIndexSubEES_Struct {
		constexpr unsigned int		SEES_SI_SuperIndex		= 0;
		constexpr unsigned int		SEES_SI_Order			= 1;
		constexpr unsigned int		SEES_SI_Parameter			= 2;
			constexpr unsigned int		SEES_SI_Occupied			= 0;
			constexpr unsigned int		SEES_SI_Asc				= 1;
			constexpr unsigned int		SEES_SI_PageSize			= 2;
			constexpr unsigned int		SEES_SI_ExpandPage		= 3;
			constexpr unsigned int		SEES_SI_RetainPage		= 4;
			constexpr unsigned int		SEES_SI_End				= 5;
			constexpr unsigned int		SEES_SI_LazySize			= 6;
	}

	bool SuperIndexSubEESTest(Element& Ele, Set& S);

	extern Set SuperIndexSubEES;

	bool SelectSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map SelectSuperIndexSubEES;

	bool SortSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map SortSuperIndexSubEES;

	bool NewSuperIndexSubEESDefaultParameterFunction(Element& Domain, Element& Range);

	extern Map NewSuperIndexSubEESDefaultParameter;

	bool NewSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map NewSuperIndexSubEES;

	bool GetInformationSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map GetInformationSuperIndexSubEES;

	bool GetSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map GetSuperIndexSuperIndexSubEES;

	bool PutInformationSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map PutInformationSuperIndexSubEES;

	bool PutSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map PutSuperIndexSuperIndexSubEES;

	bool ReadInformationSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map ReadInformationSuperIndexSubEES;

	bool ReadSuperIndexSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map ReadSuperIndexSuperIndexSubEES;

	bool GetOccupySuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map GetOccupySuperIndexSubEES;

	bool SetOccupySuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map SetOccupySuperIndexSubEES;

	bool LoginSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map LoginSuperIndexSubEES;

	bool LogoutSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map LogoutSuperIndexSubEES;

	bool DefragmentSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map DefragmentSuperIndexSubEES;

	bool FirstEmptySuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map FirstEmptySuperIndexSubEES;

	bool NextAddressSuperIndexSubEESFunction(Element& Domian, Element& Range);

	extern Map NextAddressSuperIndexSubEES;

	bool RetainSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map RetainSuperIndexSubEES;

	bool ReleaseSuperIndexSubEESFunction(Element& Domain, Element& Range);

	extern Map ReleaseSuperIndexSubEES;

	bool SuperIndexSubEESOutTestFunction(Element& Domain, Element& Range);

	extern Map SuperIndexSubEESOutTest;

	bool LoginSuperIndexSubEESMapSetFunction(Element& Domain, Element& Range);

	extern Map LoginSuperIndexSubEESMapSet;

	namespace Code_Test {
		bool SuperIndexSubEESMainTestFunction(Element& Domain, Element& Range);

		extern Map SuperIndexSubEESMainTest;
	}
}