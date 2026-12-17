#pragma once

namespace Q_A {
	// Bootstrap_Base plugin private intentionality super-index space.
	// Base 0x20000 is independent of the kernel IntentionalitySuperIndex (0x10000)
	// and the legacy Intentionality_SuperIndex_Old (0xffff). The legacy base plus
	// slot codes (<=39) would overflow into the kernel range, hence the move.
	namespace BootstrapIntentionalitySuperIndex {
		constexpr unsigned int ISIOffset	= 0x20000;

		// Common slots
		constexpr unsigned int EmptyIntentionality		= 0;
		constexpr unsigned int CannedData				= 2;
		constexpr unsigned int ShowStream				= 4;

		// SBI solution object slots (same slot semantics as Intentionality_SuperIndex_Old)
		constexpr unsigned int SBIIAOI					= 1;
		constexpr unsigned int SBCNMI					= 3;
		constexpr unsigned int SBCNSI					= 4;
		constexpr unsigned int SBCNII					= 5;
		constexpr unsigned int SBCNILI					= 6;
		constexpr unsigned int SBILI					= 7;
		constexpr unsigned int SBIAOI					= 8;
		constexpr unsigned int SBCNISI					= 9;
		constexpr unsigned int SBCNISEESI				= 10;
		constexpr unsigned int SBCNIII					= 11;
		constexpr unsigned int SBILSI					= 12;
		constexpr unsigned int SBILSEESI				= 13;
		constexpr unsigned int SBILII					= 14;
		constexpr unsigned int GPIS						= 15;
		constexpr unsigned int GPISEES					= 16;
		constexpr unsigned int GPII						= 17;
		constexpr unsigned int SBICNMI					= 18;
		constexpr unsigned int SBICNSI					= 19;
		constexpr unsigned int SBICNII					= 20;
		constexpr unsigned int SBICNILI					= 21;
		constexpr unsigned int SBICNISI					= 22;
		constexpr unsigned int SBICNISEESI				= 23;
		constexpr unsigned int SBICNIII					= 24;
		constexpr unsigned int HDC						= 25;
		constexpr unsigned int SBIILI					= 26;
		constexpr unsigned int SBIILSI					= 27;
		constexpr unsigned int SBIILSEESI				= 28;
		constexpr unsigned int SBIILII					= 29;
		constexpr unsigned int SBRI						= 30;
		constexpr unsigned int SBRISI					= 31;
		constexpr unsigned int SBRISEESI				= 32;
		constexpr unsigned int SBRIII					= 33;
		constexpr unsigned int SBRLI					= 34;
		constexpr unsigned int SBRLISI					= 35;
		constexpr unsigned int SBRLISEESI				= 36;
		constexpr unsigned int SBRLIII					= 37;
		constexpr unsigned int GAIO						= 38;
		constexpr unsigned int ISIAI					= 39;

		// Plugin-private knowledge-base object dictionary super-index (the dictionary object itself)
		constexpr unsigned int BootstrapSIID			= 40;

		// Plugin registration super-index inside CoreKRSManager
		constexpr unsigned int BootstrapKRSM			= 41;

		// 自举构建用解决方案——高区保留质性类型码（SI = ISIOffset+0x8100 = 164096），
		// 与内核 ISIOffset+0x8100/0x8101 内部挂接质性同惯例，避开低位对象分配区间。
		// 依赖自举构建的知识库在其"知识库基础信息"实例上以此质性挂接
		// "特殊字典意向性对象"超索引（质料）：该对象 CannedData 槽存 SMIMD
		// 序列化流——即自举专用单节点父任务字典，服务于匹配中判定/选择以及
		// 解决方案工厂二次加工等启发性任务的替换。自举流程读字典对象后经
		// InformationToSMIMD 得到具体字典，登录进自举专用 BSDM。
		constexpr unsigned int BootstrapInspireSolution = 0x8100;

		// 自举构建分支候选与专属筛选方案登记质性（SI = ISIOffset+0x8102 = 164098）。
		// 任意知识库可在其"知识库基础信息"实例上以此质性挂接"分支筛选声明意向性对象"超索引（质料），
		// 该对象 CannedData 槽存 UTF-8 TSV 行：
		//   problem<TAB>filter_solution<TAB>candidate_stem<TAB>param_or_symbol[<TAB>expected_value[<TAB>next_key]]
		// 装载期自动为每个 problem 建立独立 BEPD 候选页（初始 AllowLoad=false）并绑定专属筛选方案键。
		constexpr unsigned int BootstrapInspireBranchFilter = 0x8102;
	}

	// 自举构建字典管理语境常量——总元素环境检索器（EES）内一个固定语境的
	// 检索坐标。字典管理（Inspire BSDM）本体注册在该语境的固定项下，
	// 之后所有相关操作都经检索信息 {SI(ContextSI), SI(DictionariesManagerSI)}
	// 由对应子元素环境检索器解析访问。
	//
	// 子检索器类型固定为 SuperIndexSubEES（检索信息=超索引元素，与
	// 字典对象超索引键同构，且与各 KRS 语境同型）——以后一律使用该类型。
	//
	// 代码中直接引用本常量；脚本语言中以超索引型常量参数生成相同检索信息
	// （SLPD BaseInformation=SI 值 0xFF00 与 1），拼装 {语境SI, 项SI, EES}
	// 即可调用 EES 各操作 Map 访问字典管理。
	namespace BootstrapInspireContext {
		// 固定语境超索引：不经 ApplySubEESSuperIndex 动态分配
		// （动态值无法作为脚本常量引用）。取 0xFF00 高区值避开
		// KRS 语境自 1 递增的低段区间，直接与 EES 登记。
		constexpr unsigned int ContextSI = 0xFF00;

		// 语境内字典管理本体的固定项超索引（检索信息常量）。
		constexpr unsigned int DictionariesManagerSI = 1;

		// 语境内自举构建专用引擎（KRSPDZ 本体）的固定项超索引：
		// 引擎的 KRSPDZ_QuestionMap 即"特殊问答流图"（启发性父问题的宿主图），
		// KRSPDZ_SolutionManager 即系统解决方案管理（分派产出的解登录于此，
		// 经引擎 Replace 阶段替换到特殊问答流图）；KRSPDZ_EES 共享全局总元素
		// 环境检索器。脚本以超索引常量 SI(0xFF00)/SI(2) 拼装检索信息访问。
		constexpr unsigned int KRSPDZSI = 2;

		// 语境内地址生成器管理器的固定项超索引：绑定到特殊问答流图
		// （SetAddressCreaterManagerMap），专属解决方案工厂经它向特殊图
		// 申请新节点地址（SolutionFactoryAskAddress → NextAddressCreaterManager
		// → ExpandQuestionFlowMap）。脚本常量 SI(0xFF00)/SI(3)。
		constexpr unsigned int AddressCreaterSI = 3;
	}
}