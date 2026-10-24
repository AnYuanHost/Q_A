#pragma once
namespace Q_A {
	namespace ContextIntentionalitySuperIndex {
		// 语境知识库私有意向性超索引基址。
		// 选取 0x90000：不与内核(0x10000)/自举(0x20000)/常量(0x70000)/
		// 服务(0x80000) 区间冲突，编码中间字节与 0x70000/0x80000 同形态，
		// 避开 UIntToSuperIndex 段边界编码缺陷段（0x40000/0x50000）。
		constexpr unsigned int ISIOffset = 0x90000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 589824 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 589825 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 589826 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 589827 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 589828 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x90026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x9004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x9004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x9004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 589829 通用映射符号表实例对象
		constexpr unsigned int ContextKRSM = 41;			// CoreKRSManager 登记键码（保留）

		// ===== 通用映射符号表键码（映射身份，库私有空间）=====
		constexpr unsigned int MapContextApply = 8;			// 0x90008
		constexpr unsigned int MapContextEnsure = 9;		// 0x90009
		constexpr unsigned int MapContextLogout = 10;		// 0x9000A
		constexpr unsigned int MapContextSelect = 11;		// 0x9000B
		constexpr unsigned int MapContextAssign = 12;		// 0x9000C
		constexpr unsigned int MapContextAssignUnset = 13;	// 0x9000D
		constexpr unsigned int MapContextInherit = 14;		// 0x9000E
		constexpr unsigned int MapContextNew = 15;			// 0x9000F

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 589824
		constexpr unsigned int ObjectEnd = 5;	// 589829

		// ===== 内核侧登记链对象（内核 0x10000 空间）=====
		constexpr unsigned int EntrySI = 65628;		// 入口对象（ShowStream + 启动信息链）
		constexpr unsigned int StartInfoSI = 65629;	// 启动信息实例
		constexpr unsigned int DllSI = 65630;		// 动态链接库地址信息实例
		constexpr unsigned int FolderSI = 65631;	// 文件夹地址信息实例
		constexpr unsigned int RelativeSI = 65632;	// 相对地址信息实例
	}
}
