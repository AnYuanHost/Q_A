#pragma once
namespace Q_A {
	namespace WorkshopIntentionalitySuperIndex {
		// 工作坊知识库私有意向性超索引基址。
		// 选取 0xA0000：不与内核(0x10000)/自举(0x20000)/常量(0x70000)/
		// 服务(0x80000)/语境(0x90000) 区间冲突（0xA0000 段 SI 编码往返
		// 已经过全段 65536 值验证——W1-1 审计）。
		constexpr unsigned int ISIOffset = 0xA0000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 655360 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 655361 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 655362 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 655363 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 655364 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0xA0026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0xA004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0xA004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0xA004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 655365 通用映射符号表实例对象

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 655360
		constexpr unsigned int ObjectEnd = 5;	// 655365
	}
}
