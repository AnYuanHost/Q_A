#pragma once

namespace Q_A {
	namespace Intentionality_SuperIndex_Old {
	  constexpr unsigned int ISIOffset	= 0xffff;
		constexpr unsigned int EmptyIntentionality		= 0;
		constexpr unsigned int SBIIAOI					= 1;
		constexpr unsigned int CannedData				= 2;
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
	}

	namespace IntentionalitySuperIndex {
	  constexpr unsigned int ISIOffset = 0xffff + 1;
		constexpr unsigned int ISIMI						= 0;
		constexpr unsigned int One_SuperIndex				= 1;
		constexpr unsigned int CannedData					= 2;
		constexpr unsigned int SIIDI						= 3;
		constexpr unsigned int ShowStream					= 4;

		constexpr unsigned int QAFMSMI						= 5;
		constexpr unsigned int QAFMSNSI						= 6;
		constexpr unsigned int QAFMSILI						= 7;
		constexpr unsigned int QAFMSDI						= 8;

		constexpr unsigned int SBRQAFM						= 9;
		constexpr unsigned int SARQAFM						= 10;

		constexpr unsigned int SRPI							= 11;
		constexpr unsigned int SLIPI						= 13;
		constexpr unsigned int SLOPI						= 25;
		constexpr unsigned int SRCI							= 15;

		constexpr unsigned int SDMS							= 34;

		constexpr unsigned int SolutionSet					= 35;

		constexpr unsigned int SDS							= 36;

		constexpr unsigned int E_Belong_S					= 38;

		constexpr unsigned int SolutionInformationManager	= 39;

		constexpr unsigned int SLEMMapInformation			= 41;

		constexpr unsigned int FileAddress					= 12;
		
		constexpr unsigned int LanguageFile					= 19;
		constexpr unsigned int ParameterFile				= 44;

		constexpr unsigned int CoreKRSDictionaries			= 22;
		constexpr unsigned int CoreKRSDExecuteInformation	= 21;
		constexpr unsigned int CoreKRSDDllAddress			= 55;

		// 启动信息实例上的"依赖知识库"质性类型对象（内核 KRS 对象 65600）。
		constexpr unsigned int CoreKRSDependInformation		= 64;

		constexpr unsigned int CoreKRSElementTable			= 75;
		constexpr unsigned int CoreKRSMapTable				= 76;

		constexpr unsigned int CoreKRSBaseInformation		= 77;

		// 内核知识库基础信息实例上的"启动解决方案"挂接质性：
		// 质料为启动解决方案意向性对象超索引，标准启动流程据此定位并执行。
		constexpr unsigned int CoreKRSStartupSolution		= 78;

		// 启动信息实例上的"依赖库质性符号表/质料符号表"挂接质性。
		// 取内核段高区保留值（ISIOffset+0x8100/0x8101 → SI 98560/98561），
		// 避开低位对象分配区间（内核管理器自 65604 起单向增长）。
		// 质料为符号表实例对象超索引；仅作内部挂接质性，无对应类型对象文件。
		constexpr unsigned int CoreKRSQualitySymbolTable	= 0x8100;
		constexpr unsigned int CoreKRSMaterialSymbolTable	= 0x8101;

		// 统一跨知识库意向性引用符号表约定（非内核知识库均以 0 为超索引起始地址）：
		//   - 系统内核知识库 KRS_Base 固定统一管理超索引 ID = 0x10000 (65536)；
		//   - 各 0 基知识库在对象 4（BaseInformation）上以质性 CoreKRSCrossSymbolHook (0x8100)
		//     挂接本库「跨知识库意向性引用符号表」实例对象超索引 SymTabSI；
		//   - 符号表对象内每条序偶为：<SI(LocalSymSI)> -> <[u32 len1][SI(KRS_SuperIndex)][u32 len2][SI(TargetObjSI)]>，
		//     其中 LocalSymSI 分配在 [CoreKRSCrossSymbolBase, CoreKRSCrossSymbolEnd) = [0x01800000, 0x01820000) 子段
		//     （4 字节双射 base-256 编码首二字节为 0x00,0x7E..0x80，与 0..65535 库内对象、0x10000 内核段、小整数 UInt、时间戳及任意 UTF-8/GBK 文本彻底正交）。
		constexpr unsigned int CoreKRSBaseAnchorUid			= 0x10000;
		constexpr unsigned int CoreKRSCrossSymbolBase		= 0x01800000;
		constexpr unsigned int CoreKRSCrossSymbolEnd		= 0x01820000;
		constexpr unsigned int CoreKRSCrossSymbolHook		= 0x8100;
	}
}