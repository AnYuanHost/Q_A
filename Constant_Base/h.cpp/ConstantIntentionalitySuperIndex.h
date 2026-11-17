#pragma once
namespace Q_A {
	namespace ConstantIntentionalitySuperIndex {
		// 常量知识库私有意向性超索引基址。
		// 选取 0x70000：不与内核(0x10000)/自举(0x20000)/测试(0x30000,0x60000)
		// 区间冲突，且编码中间字节为 0xFF——避开 UIntToSuperIndex 段边界
		// 编码缺陷段（0x40000/0x50000）。
		constexpr unsigned int ISIOffset = 0x70000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 458752 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 458753 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 458754 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 458755 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 458756 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x70026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x7004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x7004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x7004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 458757 通用映射符号表实例对象
		constexpr unsigned int ConstantKRSM = 41;			// CoreKRSManager 登记键码（保留）

		// ===== 通用映射符号表键码（映射身份，库私有空间）=====
		constexpr unsigned int MapConstantLoginString = 8;		// 0x70008
		constexpr unsigned int MapConstantLoginUInt = 9;		// 0x70009
		constexpr unsigned int MapConstantLoginSuperIndex = 10;	// 0x7000A
		constexpr unsigned int MapConstantLoginBool = 11;		// 0x7000B
		constexpr unsigned int MapConstantLoginEmpty = 12;		// 0x7000C

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 458752
		constexpr unsigned int ObjectEnd = 5;	// 458757
	}
}

		// 8 比特常量：用于写入 EES 的 8Bit 引用槽（如 Quote_ElementEnvironmentSearcher）。
		// 该槽的量是 SubEES_8Bit_Code（0..11），单字节，不是 UInt。
		constexpr unsigned int MapConstantLogin8Bit = 13;	// 0x7000D