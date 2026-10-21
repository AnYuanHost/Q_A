#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	namespace CoreKRSLibMapManager_Struct {
		constexpr unsigned int IMM_Order			= 0;
		constexpr unsigned int IMM_Parameter		= 1;
			constexpr unsigned int IMM_End				= 0;

		constexpr unsigned int IMM_OrderSize		= 2;
			constexpr unsigned int IMM_Information		= 0;
			constexpr unsigned int IMM_ElementCategory	= 1;
	}

	namespace CoreKRSLibMapManager_TypeName {
		extern const char* Element_TypeName;
		extern const char* Set_TypeName;
		extern const char* Map_TypeName;

		constexpr unsigned int Element_Type		= 0;
		constexpr unsigned int Set_Type			= 1;
		constexpr unsigned int Map_Type			= 2;
	}

	bool CoreKRSLibMapManagerTest(Element& Ele, Set& S);

	extern Set CoreKRSLibMapManager;

	bool NewCoreKRSLibMapManagerFunction(Element& Domain, Element& Range);

	extern Map NewCoreKRSLibMapManager;

	bool SortCoreKRSLibMapManagerFunction(Element& Domain, Element& Range);

	extern Map SortCoreKRSLibMapManager;

	bool FstreamStructCoreKRSLibMapManagerFunction(Element& Domain, Element& Range);

	extern Map FstreamStructCoreKRSLibMapManager;

	bool ReleaseCoreKRSLibMapManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseCoreKRSLibMapManager;

	namespace DllElementManager_Struct {
		constexpr unsigned int DEM_SuperIndex		= 0;
		constexpr unsigned int DEM_Order			= 1;
		constexpr unsigned int DEM_Dll				= 2;
		constexpr unsigned int DEM_Parameter		= 3;
			constexpr unsigned int DEM_End				= 0;

		constexpr unsigned int DEM_OrderSize		= 3;
			constexpr unsigned int DEM_Information		= 0;
			// 符号类型码（Element/Set/Map），由构造写入、随持久化落盘。
			constexpr unsigned int DEM_ElementCategory	= 1;
			constexpr unsigned int DEM_Element			= 2;
	}

	bool DllElementManagerTest(Element& Ele, Set& S);

	extern Set DllElementManager;

	bool NewDllElementManagerFunction(Element& Domain, Element& Range);

	extern Map NewDllElementManager;

	bool SetDllElementManagerSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetDllElementManagerSuperIndex;

	bool ReadDllElementManagerSuperIndexFunction(Element& Domain, Element& Range);

	extern Map ReadDllElementManagerSuperIndex;

	bool SetDllElementManagerDllFunction(Element& Domain, Element& Range);

	extern Map SetDllElementManagerDll;

	bool GetDllElementManagerDllFunction(Element& Domain, Element& Range);;

	extern Map GetDllElementManagerDll;

	bool SelectDllElementManagerFunction(Element& Domain, Element& Range);

	extern Map SelectDllElementManager;

	bool ReadDllElementManagerElementFunction(Element& Domain, Element& Range);

	extern Map ReadDllElementManagerElement;

	// 持久化：符号清单{符号名,类型码}落盘为流；解析地址为运行期产物不落盘，
	// DataTo 重建成"未解析"清单态（Element 槽空位），由调用方按 DEM_Dll 重解析。
	// ToData：Domain=DllElementManager，Range=数据流。
	bool DllElementManagerToDataFunction(Element& Domain, Element& Range);

	extern Map DllElementManagerToData;

	// DataTo：Domain=数据流，Range=DllElementManager（Order/Parameter 重建）。
	bool DataToDllElementManagerFunction(Element& Domain, Element& Range);

	extern Map DataToDllElementManager;

	bool ReleaseDllElementManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseDllElementManager;
}
