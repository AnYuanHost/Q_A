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

		constexpr unsigned int CoreKRSD_OrderSize		= 5;
			constexpr unsigned int CoreKRSD_SuperIndex		= 0;
			constexpr unsigned int CoreKRSD_Context			= 1;
			constexpr unsigned int CoreKRSD_DependOrder		= 2;
			// 该知识库内"知识库基础信息"意向性对象的超索引（运行期装填）。
			constexpr unsigned int CoreKRSD_BaseInformation	= 3;
			// 该知识库启动信息记录（KRIR 数据元素，随字典序列化流持久化）。
			constexpr unsigned int CoreKRSD_StartupInfo		= 4;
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
	// 基础信息存取：BaseInformation 槽记录该知识库内"知识库基础信息"意向性对象的
	// 超索引（E_Belong_S→CoreKRSBaseInformation 的实例）。运行期装填，不随序列化。
	// Read：Domain={登记超索引, 字典}，Range |= 基础信息超索引共享视图。
	bool ReadCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDictionariesBaseInformation;

	// Get：Domain={登记超索引, 字典}，Range &= 移出基础信息超索引（槽复位空位）。
	bool GetCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSDictionariesBaseInformation;

	// Put：Domain={登记超索引, 基础信息超索引}，Range=字典；转交进该登记项的基础信息槽。
	bool PutCoreKRSDictionariesBaseInformationFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSDictionariesBaseInformation;

	// 启动信息记录存取：StartupInfo 槽记录该知识库登记启动信息的数据元素
	// （KRIR 记录字节：名/文件夹/相对地址/字典SI/Dll/依赖流/附属实例链），
	// 随 CoreKRSDictionariesToData 序列化持久化进字典对象 CannedData——
	// 登记管理信息统一为"构建管理字典的信息"，不再经意向性对象链展开。
	// 空槽表示遗留启动信息链格式。
	// Read：Domain={登记超索引, 字典}，Range |= 记录元素共享视图。
	bool ReadCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDictionariesStartupInfo;

	// Get：Domain={登记超索引, 字典}，Range &= 移出记录元素（槽复位空位）。
	bool GetCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range);

	extern Map GetCoreKRSDictionariesStartupInfo;

	// Put：Domain={登记超索引, 记录元素}，Range=字典；转交进该登记项的启动信息槽。
	bool PutCoreKRSDictionariesStartupInfoFunction(Element& Domain, Element& Range);

	extern Map PutCoreKRSDictionariesStartupInfo;

	bool ReadCoreKRSDependObjectFunction(Element& Domain, Element& Range);

	extern Map ReadCoreKRSDependObject;

	// 知识库基础信息 / 符号表实例桥接（KRS_Lib 静态库层）：
	// 基础信息实例 = 库内对象 {E_Belong_S → CoreKRSBaseInformation}，
	// 其 {CoreKRSElementTable → 符号表实例SI} 挂接 DLL 公开符号表对象。
	// 符号表实例对象 = {CannedData → DllElementManagerToData 流}（{符号名,类型码} 清单）。
	// 域参数 KRSOffset 为当前库的意向性超索引基址（显式传入，不依赖 CMD 全局切换）。

	// ReadBaseInformationElementTable：Domain={KRSOffset UInt, 字典, 登记超索引, EES}，
	// Range=符号表实例超索引（拷贝）。经登记项 BaseInformation 槽读基础信息实例并取
	// CoreKRSElementTable 槽质料。未登记/未挂接抛异常。
	bool CoreKRSReadBaseInformationElementTableFunction(Element& Domain, Element& Range);

	extern Map CoreKRSReadBaseInformationElementTable;

	// ReadBaseInformationMapTable：Domain={KRSOffset UInt, 字典, 登记超索引, EES}，
	// Range=映射符号表实例超索引（拷贝）。经登记项 BaseInformation 槽读基础信息实例
	// 并取 CoreKRSMapTable 槽质料。未登记/未挂接抛异常。
	bool CoreKRSReadBaseInformationMapTableFunction(Element& Domain, Element& Range);

	extern Map CoreKRSReadBaseInformationMapTable;

	// LoadElementTable：Domain={KRSOffset UInt, 字典, 登记超索引, EES, WinDll, 符号表实例SI}，
	// Range=DllElementManager（拥有）。读符号表实例 CannedData 流重建 DEM，并按 WinDll 重解析
	// 每个符号（GetProcAddress）。
	bool CoreKRSLoadElementTableFunction(Element& Domain, Element& Range);

	extern Map CoreKRSLoadElementTable;

	// SaveElementTable：Domain={KRSOffset UInt, 字典, 登记超索引, EES, 符号表实例SI, DEM}。
	// DEM 清单写回符号表实例对象 CannedData 槽并落回语境。
	bool CoreKRSSaveElementTableFunction(Element& Domain, Element& Range);

	extern Map CoreKRSSaveElementTable;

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