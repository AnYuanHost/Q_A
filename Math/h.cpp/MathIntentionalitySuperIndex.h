#pragma once
namespace Q_A {
	namespace MathIntentionalitySuperIndex {
		// 数学知识库私有意向性超索引基址。
		// 选取 0x2A0000：不与内核(0x10000)/自举(0x20000)/常量(0x70000)/
		// 服务(0x80000)/语境(0x90000)/工作坊(0xA0000)/Assist(0xB0000)/
		// Epi(0x220000)/Filter(0x250000) 冲突；中间字节 0xFF 避开
		// UIntToSuperIndex 段边界编码缺陷段（0x40000/0x50000）。
		constexpr unsigned int ISIOffset = 0x2A0000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 2752512 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 2752513 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 2752514 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 2752515 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 2752516 基础信息实例对象

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 2752517 通用映射符号表实例对象
		constexpr unsigned int MathKRSM = 41;				// CoreKRSManager 登记键码

		// ===== 数学问题键（跨库启发性父问题，MapInformation 键）=====
		// 其他知识库以 BootstrapPostInspireQuestion(Engine, MathXxxKey) 抛出
		// 带参数 {OperandA, OperandB} 的挂起节点；Math_KRS 的 Inspire 字典
		// 条目以同名键登记解法，捕获→构建→计算→回写结果槽。
		constexpr unsigned int MathUIntAddKey = 16;		// 0x2A0010
		constexpr unsigned int MathUIntSubKey = 17;
		constexpr unsigned int MathUIntMulKey = 18;
		constexpr unsigned int MathUIntDivKey = 19;
		constexpr unsigned int MathUIntModKey = 20;
		constexpr unsigned int MathUIntPowKey = 21;
		constexpr unsigned int MathIntAddKey = 22;
		constexpr unsigned int MathIntSubKey = 23;
		constexpr unsigned int MathIntMulKey = 24;
		constexpr unsigned int MathIntDivKey = 25;
		constexpr unsigned int MathIntModKey = 26;
		constexpr unsigned int MathIntPowKey = 27;
		constexpr unsigned int MathDoubleAddKey = 28;
		constexpr unsigned int MathDoubleSubKey = 29;
		constexpr unsigned int MathDoubleMulKey = 30;
		constexpr unsigned int MathDoubleDivKey = 31;
		constexpr unsigned int MathDoubleModKey = 32;
		constexpr unsigned int MathDoublePowKey = 33;

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 2752512
		constexpr unsigned int ObjectEnd = 5;	// 2752517
	}
}
