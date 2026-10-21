#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	namespace CoreKRSDictionaries_Struct {
		constexpr unsigned int CoreKRSD_Order			= 0;
		constexpr unsigned int CoreKRSD_Parameter		= 1;
			constexpr unsigned int CoreKRSD_PageSize		= 0;
			constexpr unsigned int CoreKRSD_End				= 1;
			constexpr unsigned int CoreKRSD_ExpandSize		= 2;
			constexpr unsigned int CoreKRSD_RetainSize		= 3;

		constexpr unsigned int CoreKRSD_OrderSize		= 3;
			constexpr unsigned int CoreKRSD_SuperIndex		= 0;
			constexpr unsigned int CoreKRSD_Context			= 1;
			constexpr unsigned int CoreKRSD_DependOrder		= 2;
	}

	bool CoreKRSDictionariesTest(Element& Ele, Set& S);

	extern Set CoreKRSDictionaries;

	bool NewCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSDictionaries;

	bool LoginCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSDictionaries;

	bool LogoutCoreKRSDictionariesFunction(Element& Doamin, Element& Range);

	extern Map LogoutCoreKRSDictionaries;

	bool DefragmentCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map DefragmentCoreKRSDictionaries;

	bool SortCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortCoreKRSDictionaries;

	bool ReadCoreKRSDictionariesContextFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDictionariesContext;

	bool GetCoreKRSDictionariesContextFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSDictionariesContext;

	bool PutCoreKRSDictionariesContextFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSDictionariesContext;

	// 依赖管理：登记项 DependOrder 槽记录其声明依赖的其他知识库入口超索引。
	// Read：Domain={登记超索引, 字典}，Range |= 依赖序共享视图（未登记/无依赖得空元素）。
	bool ReadCoreKRSDictionariesDependFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDictionariesDepend;

	// Login：Domain={登记超索引, 依赖入口超索引}，Range=字典；深拷贝追加进依赖序，
	// 重复依赖 throw。
	bool LoginCoreKRSDependFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSDepend;

	// Logout：Domain={登记超索引, 依赖入口超索引}，Range=字典；移除并释放该依赖项，
	// 未登记/无此依赖 throw。
	bool LogoutCoreKRSDependFunction(Element& Domain, Element& Range);

	extern Map LogoutCoreKRSDepend;

	// 依赖级联对象读取：Domain={字典, 当前知识库入口SI, 目标对象SI, EES}，
	// Range 得目标意向性对象视图。先在当前知识库自身语境读取；未命中则沿
	// DependOrder 依赖图 DFS（访问集防环，支持 A→B→C 多级传递）逐级语境读取；
	// 全部语境均未命中 throw。调用方负责 Zero 视图解绑。
	bool ReadCoreKRSDependObjectFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDependObject;

	bool SelectCoreKRSQualityContextFunction(Element& Domain, Element& Range);

	extern Map SelectCoreKRSQualityContext;

	bool CoreKRSDictionariesToDataFunction(Element& Domain, Element& Range);

	extern Map CoreKRSDictionariesToData;

	bool DataToCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map DataToCoreKRSDictionaries;

	bool ReleaseCoreKRSDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSDictionaries;

	namespace CoreKRSManager_Struct {
		constexpr unsigned int CoreKRSM_Order			= 0;
		constexpr unsigned int CoreKRSM_Parameter		= 1;
			constexpr unsigned int CoreKRSM_End				= 0;
			constexpr unsigned int CoreKRSM_PageSize		= 1;
			constexpr unsigned int CoreKRSM_ExpandSize		= 2;
			constexpr unsigned int CoreKRSM_RetainSize		= 3;
			constexpr unsigned int CoreKRSM_EmptyNumber		= 4;
		
		constexpr unsigned int CoreKRSM_OrderSize		= 3;
			constexpr unsigned int CoreKRSM_SuperIndex		= 0;
			constexpr unsigned int CoreKRSM_Dll				= 1;
			constexpr unsigned int CoreKRSM_KRSDictionaries	= 2;	
	}

	bool CoreKRSManagerTest(Element& Ele, Set& S);

	extern Set CoreKRSManager;

	bool NewCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSManager;

	bool DictionariesConstructCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map DictionariesConstructCoreKRSManager;

	bool LoginCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSManager;

	bool LogoutCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutCoreKRSManager;

	bool SelectCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map SelectCoreKRSManager;

	bool SortCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map SortCoreKRSManager;

	bool DefragmentCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map DefragmentCoreKRSManager;

	bool ReadCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSManagerDll;

	bool GetCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSManagerDll;

	bool PutCoreKRSManagerDllFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSManagerDll;

	bool ReadCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSManagerUMap;

	bool GetCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSManagerUMap;

	bool PutCoreKRSManagerUMapFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSManagerUMap;

	bool ReleaseCoreKRSManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSManager;

}