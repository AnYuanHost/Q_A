#pragma once
namespace Q_A {
	namespace ServiceIntentionalitySuperIndex {
		// 服务知识库私有意向性超索引基址。
		// 选取 0x80000：不与内核(0x10000)/自举(0x20000)/测试(0x30000,0x60000)
		// /常量(0x70000) 区间冲突；避开 UIntToSuperIndex 段边界编码
		// 缺陷段（0x40000/0x50000）。
		constexpr unsigned int ISIOffset = 0x80000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 524288 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 524289 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 524290 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 524291 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 524292 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x80026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x8004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x8004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x8004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 524293 通用映射符号表实例对象
		constexpr unsigned int ServiceKRSM = 41;			// CoreKRSManager 登记键码（保留）

		// ===== 通用映射符号表键码（映射身份，库私有空间）=====
		constexpr unsigned int MapServiceEncode = 8;			// 0x80008
		constexpr unsigned int MapServiceDecode = 9;			// 0x80009
		constexpr unsigned int MapServiceRequestNext = 10;		// 0x8000A
		constexpr unsigned int MapServiceRespond = 11;			// 0x8000B
		constexpr unsigned int MapServiceField = 12;			// 0x8000C

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 524288
		constexpr unsigned int ObjectEnd = 5;	// 524293
	}
}
