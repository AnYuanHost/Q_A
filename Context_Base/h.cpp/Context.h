#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ContextIntentionalitySuperIndex.h"

namespace Q_A {
	// ===== 语境指令（通用映射公开符号）=====
	// 语境库为脚本语言的语境加工提供基本方法，分两组：
	// A. 语境（SubEES）生命周期——向总元素环境检索器申请/构造/注册/注销：
	//    ContextApply    Domain={EES}            → Range=新语境SI元素
	//    ContextEnsure   Domain={语境SI, EES}    → Range=Bool（固定语境幂等确保，
	//                    0xFF00 先例通用化：探测→未注册构 SubEES 直登，不走 Apply）
	//    ContextLogout   Domain={语境SI, EES}    → Range=Bool
	// B. 语境信息（SLCD {语境信息键→语境SI}）管理与分配：
	//    ContextSelect       Domain={SLCD, 键}        → Range=语境SI元素（未指派为空）
	//    ContextAssign       Domain={SLCD, 键, 语境SI} → Range=Bool（条目存在才写）
	//    ContextAssignUnset  Domain={SLCD, 语境SI}    → Range=UInt 指派数
	//                        （只填空缺：SI 槽为空的条目统一指派，不覆盖已指派/继承结果）
	//    ContextInherit      Domain={源, 目标SLCD}     → Range=UInt 继承数
	//                        （源可为 SMRP 匹配包(自动取 SMPP_Context)/
	//                        SMPP 参数包/SLCD——同键未指派项继承已指派语境）
	//    ContextNew          Domain=空                 → Range=空 SLCD
	bool ContextApplyFunction(Element& Domain, Element& Range);
	bool ContextEnsureFunction(Element& Domain, Element& Range);
	bool ContextLogoutFunction(Element& Domain, Element& Range);
	bool ContextSelectFunction(Element& Domain, Element& Range);
	bool ContextAssignFunction(Element& Domain, Element& Range);
	bool ContextAssignUnsetFunction(Element& Domain, Element& Range);
	bool ContextInheritFunction(Element& Domain, Element& Range);
	bool ContextNewFunction(Element& Domain, Element& Range);
}
extern "C" {
	// Map 对象本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取得
	// Map* 装配通用映射检索器（UMS 键 = 公开名流）。
	__declspec(dllexport) extern Q_A::Map ContextApply;
	__declspec(dllexport) extern Q_A::Map ContextEnsure;
	__declspec(dllexport) extern Q_A::Map ContextLogout;
	__declspec(dllexport) extern Q_A::Map ContextSelect;
	__declspec(dllexport) extern Q_A::Map ContextAssign;
	__declspec(dllexport) extern Q_A::Map ContextAssignUnset;
	__declspec(dllexport) extern Q_A::Map ContextInherit;
	__declspec(dllexport) extern Q_A::Map ContextNew;
}
namespace Q_A {
	// ===== 语境知识库数据对象生成（测试/生成器用）=====
	// 在 KRS\Context_KRS\ 写 589824-589829 六个意向性对象文件
	// （管理者/首页/包含信息/管理者字典/基础信息实例/映射符号表实例），
	// 并向内核 KRS_Base 写登记链对象 65628-65632 + 更新字典对象 65558
	// 与内核 ISID(65539)/首页(65537) 覆盖区间到 65632。
	// 幂等：已有登记项则跳过重复登记。
	bool ContextGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ContextGenerateKRSData;
}
